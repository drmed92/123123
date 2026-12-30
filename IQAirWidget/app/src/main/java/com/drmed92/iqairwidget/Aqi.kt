package com.drmed92.iqairwidget

import android.app.AlarmManager
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.SharedPreferences
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.DashPathEffect
import android.graphics.Paint
import android.graphics.Typeface
import android.graphics.drawable.Icon
import android.os.PowerManager
import android.text.format.DateFormat
import android.util.SizeF
import android.widget.RemoteViews
import org.json.JSONException
import org.json.JSONObject
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import java.net.UnknownHostException
import java.time.Duration
import java.time.Instant
import java.time.LocalDateTime
import java.time.LocalTime
import java.time.ZoneOffset
import java.time.temporal.ChronoUnit
import java.util.Date
import kotlin.math.floor
import kotlin.math.min
import kotlin.math.roundToInt

/** One air reading ready to display: outdoor from IQAir, or indoor from a ThingSpeak sensor channel. */
class Reading(val aqi: Int, val place: String, val tempC: Int?, val humidity: Int?, val detail: String, val co2: Int? = null) {
    companion object {
        private val POLLUTANTS = mapOf("p2" to "PM2.5", "p1" to "PM10", "o3" to "Ozone", "n2" to "NO₂", "s2" to "SO₂", "co" to "CO")

        /** From the `data` object of IQAir /v2/city. */
        fun outdoor(data: JSONObject): Reading {
            val current = data.getJSONObject("current")
            val pollution = current.getJSONObject("pollution")
            val weather = current.getJSONObject("weather")
            val main = pollution.optString("mainus")
            return Reading(
                pollution.getInt("aqius"), data.getString("city"), weather.getInt("tp"), weather.getInt("hu"),
                "${POLLUTANTS[main] ?: main} · 🌬 %.1f m/s".format(weather.optDouble("ws", 0.0)),
            )
        }

        /**
         * From ThingSpeak feeds.json?results=1. Fields are found by name (pm2.5, pm10, co2, temp, hum), not position.
         * [correct] applies the EPA's US-wide correction for Plantower sensors (Barkjohn 2021), which read high in humid air.
         */
        fun indoor(json: JSONObject, correct: Boolean = false): Reading {
            val channel = json.getJSONObject("channel")
            val feed = json.getJSONArray("feeds").getJSONObject(0)
            fun field(vararg names: String) = (1..8)
                .firstOrNull { channel.optString("field$it").lowercase().filter(Char::isLetterOrDigit) in names }
                ?.let { feed.optString("field$it").toDoubleOrNull() }
            val raw = field("pm25") ?: throw JSONException("no PM2.5 reading")
            val humidity = field("hum", "humidity")
            // shortcut: the 2021 linear fit is meant for readings under ~343 µg/m³; above that EPA's 2023 piecewise fit is better
            val pm25 = if (correct && humidity != null) maxOf(0.0, 0.524 * raw - 0.0862 * humidity + 5.75) else raw
            val co2 = field("co2")?.roundToInt()
            val pmText = if (pm25 == raw) "PM2.5 $raw µg/m³" else "PM2.5 %.1f µg/m³ (raw %s)".format(pm25, raw)
            return Reading(
                maxOf(Aqi.aqiPm25(pm25), field("pm10")?.let { Aqi.aqiPm10(it) } ?: 0),
                "Indoor", field("temp", "temperature")?.roundToInt(), humidity?.roundToInt(),
                listOfNotNull(co2?.let { "CO₂ $it ppm" }, pmText).joinToString(" · "), co2,
            )
        }
    }
}

/**
 * Hourly forecast for today and tomorrow at the outdoor city (Open-Meteo air quality, CAMS model driven by weather), local time.
 * AQI is computed per hour from PM2.5/PM10 like the indoor sensor's; Open-Meteo's own us_aqi is a 24 h average that hides spikes.
 */
class Forecast(val hours: List<String>, val aqi: List<Int?>, val dust: List<Double?>, private val utcOffsetSec: Int) {
    /** The current hour's index in the city's local time; -1 once the forecast no longer covers it. */
    fun nowIndex(nowMs: Long): Int = hours.indexOf(
        LocalDateTime.ofEpochSecond(nowMs / 1000, 0, ZoneOffset.ofTotalSeconds(utcOffsetSec)).truncatedTo(ChronoUnit.HOURS).toString(),
    )

    companion object {
        fun parse(json: JSONObject): Forecast {
            val hourly = json.getJSONObject("hourly")
            fun column(name: String) = hourly.getJSONArray(name).let { a -> (0 until a.length()).map { if (a.isNull(it)) null else a.getDouble(it) } }
            val pm25 = column("pm2_5")
            val pm10 = column("pm10")
            val times = hourly.getJSONArray("time").let { a -> (0 until a.length()).map(a::getString) }
            val aqi = times.indices.map { i -> listOfNotNull(pm25[i]?.let(Aqi::aqiPm25), pm10[i]?.let(Aqi::aqiPm10)).maxOrNull() }
            return Forecast(times, aqi, column("dust"), json.getInt("utc_offset_seconds"))
        }
    }
}

object Aqi {
    const val REFRESH = "com.drmed92.iqairwidget.REFRESH"
    private const val CHANNEL = "aqi"
    private const val NOTIFICATION_ID = 1

    private const val DUST_ALARM_ID = 2
    private const val CO2_ALARM_ID = 3

    /** Default US AQI at which the dust warning starts; the app's setting overrides it. */
    const val ALERT_AQI = 180

    /** CO₂ (ppm) that vibrates once; it re-arms after the room drops below CO2_REARM. */
    const val CO2_ALARM = 1000
    private const val CO2_REARM = 900

    fun alertAqi(p: SharedPreferences) = p.getInt("alert_aqi", ALERT_AQI)

    /** The next 24 hours' outlook: [text] names the worst hour (or the station now), [alert] once it reaches the alert level. */
    class Outlook(val alert: Boolean, val text: String, val short: String, val chart: Bitmap)

    /** The text views of one reading's panel; comparison layouts have a second panel. */
    private class Panel(val bg: Int, val aqi: Int, val unit: Int, val label: Int, val place: Int, val weather: Int, val detail: Int)

    private val PANELS = listOf(
        Panel(R.id.bg, R.id.aqi, R.id.unit, R.id.label, R.id.city, R.id.weather, R.id.detail),
        Panel(R.id.bg2, R.id.aqi2, R.id.unit2, R.id.label2, R.id.city2, R.id.weather2, R.id.detail2),
    )

    // EPA US AQI breakpoints in µg/m³ (PM2.5 per the 2024 update, which IQAir also uses)
    private val AQI_BANDS = listOf(0 to 50, 51 to 100, 101 to 150, 151 to 200, 201 to 300, 301 to 500)
    private val PM25_BANDS = listOf(0.0 to 9.0, 9.1 to 35.4, 35.5 to 55.4, 55.5 to 125.4, 125.5 to 225.4, 225.5 to 325.4)
    private val PM10_BANDS = listOf(0.0 to 54.0, 55.0 to 154.0, 155.0 to 254.0, 255.0 to 354.0, 355.0 to 424.0, 425.0 to 604.0)

    fun prefs(ctx: Context): SharedPreferences = ctx.getSharedPreferences("aqi", Context.MODE_PRIVATE)

    /** The update interval, stretched to 30 min during quiet hours while the screen is off. */
    fun intervalMs(ctx: Context, p: SharedPreferences): Long {
        val minutes = p.getInt("interval", 5)
        return (if (p.getBoolean("quiet", true) && quiet(LocalTime.now().hour, screenOn(ctx))) maxOf(minutes, 30) else minutes) * 60_000L
    }

    /** Quiet hours: 22:00–07:00 with the screen off. */
    fun quiet(hour: Int, screenOn: Boolean) = !screenOn && (hour >= 22 || hour < 7)

    /** The CO₂ alarm may vibrate 09:00–22:00, and at night only while the screen is on. */
    fun co2AlarmAllowed(hour: Int, screenOn: Boolean) = screenOn || hour in 9..21

    private fun screenOn(ctx: Context) = ctx.getSystemService(PowerManager::class.java).isInteractive

    /** What a widget shows: "out" (IQAir), "in" (ThingSpeak sensor) or "both" side by side. */
    fun mode(p: SharedPreferences, widgetId: Int) = p.getString("mode_$widgetId", "out")!!

    private fun shows(mode: String, source: String) = mode == source || mode == "both"

    // Pref key prefix per source; outdoor keeps the unprefixed keys of earlier versions
    private fun prefix(source: String) = when (source) {
        "in" -> "in_"
        "fc" -> "fc_"
        else -> ""
    }

    // EPA truncates PM2.5 to 0.1 and PM10 to 1 µg/m³ before looking up the band
    fun aqiPm25(c: Double) = interpolate(floor(c * 10) / 10, PM25_BANDS)

    fun aqiPm10(c: Double) = interpolate(floor(c), PM10_BANDS)

    private fun interpolate(c: Double, bands: List<Pair<Double, Double>>): Int {
        val i = bands.indexOfFirst { c <= it.second }.takeIf { it >= 0 } ?: bands.lastIndex // above 500: extend the top band
        val (cLo, cHi) = bands[i]
        val (aLo, aHi) = AQI_BANDS[i]
        return ((aHi - aLo) * (maxOf(c, 0.0) - cLo) / (cHi - cLo) + aLo).roundToInt()
    }

    /** US AQI bands in IQAir's palette. */
    fun color(aqi: Int) = when {
        aqi <= 50 -> 0xFFA8E05F
        aqi <= 100 -> 0xFFFDD64B
        aqi <= 150 -> 0xFFFF9B57
        aqi <= 200 -> 0xFFFE6A69
        aqi <= 300 -> 0xFFA97ABC
        else -> 0xFFA87383
    }.toInt()

    fun label(aqi: Int) = when {
        aqi <= 50 -> "Good"
        aqi <= 100 -> "Moderate"
        aqi <= 150 -> "Unhealthy for sensitive groups"
        aqi <= 200 -> "Unhealthy"
        aqi <= 300 -> "Very unhealthy"
        else -> "Hazardous"
    }

    private fun textColor(aqi: Int) = if (aqi > 200) Color.WHITE else 0xDE000000.toInt()

    fun weather(r: Reading) = listOfNotNull(r.tempC?.let { "$it°C" }, r.humidity?.let { "💧$it%" }).joinToString(" · ")

    /** GETs JSON; both APIs put the failure reason in an error body, so that is parsed too. */
    private fun getJson(url: String): Pair<Int, JSONObject> {
        val conn = URL(url).openConnection() as HttpURLConnection
        conn.connectTimeout = 8000
        conn.readTimeout = 8000
        try {
            val stream = if (conn.responseCode < 400) conn.inputStream else conn.errorStream ?: throw IOException("HTTP ${conn.responseCode}")
            return conn.responseCode to JSONObject(stream.bufferedReader().use { it.readText() })
        } finally {
            conn.disconnect()
        }
    }

    /** Calls the IQAir AirVisual v2 API; failures throw with IQAir's reason, e.g. "call limit reached". */
    fun api(path: String, key: String, vararg query: Pair<String, String>): JSONObject {
        val qs = (query.toList() + ("key" to key)).joinToString("&") { (k, v) -> "$k=" + URLEncoder.encode(v, "UTF-8") }
        val (code, json) = getJson("https://api.airvisual.com/v2/$path?$qs")
        if (json.optString("status") != "success") {
            throw IOException(json.optJSONObject("data")?.optString("message")?.replace('_', ' ') ?: "HTTP $code")
        }
        return json
    }

    fun list(path: String, key: String, field: String, vararg query: Pair<String, String>): List<String> {
        val data = api(path, key, *query).getJSONArray("data")
        return (0 until data.length()).map { data.getJSONObject(it).getString(field) }
    }

    private fun thingSpeak(channel: String): JSONObject {
        val (code, json) = getJson("https://api.thingspeak.com/channels/${URLEncoder.encode(channel, "UTF-8")}/feeds.json?results=1")
        if (code >= 400) throw IOException("channel ${json.optString("error", "HTTP $code").lowercase()}")
        Reading.indoor(json) // reject unusable data before it replaces the cached reading
        val minutes = Duration.between(Instant.parse(json.getJSONArray("feeds").getJSONObject(0).getString("created_at")), Instant.now()).toMinutes()
        if (minutes > 30) throw IOException("sensor silent for $minutes min")
        return json
    }

    private fun openMeteo(lat: Double, lon: Double): JSONObject {
        val (code, json) = getJson(
            "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=$lat&longitude=$lon" +
                "&hourly=pm10,pm2_5,dust&timezone=auto&forecast_days=2",
        )
        if (code >= 400) throw IOException(json.optString("reason", "HTTP $code"))
        Forecast.parse(json) // reject unusable data before it replaces the cached forecast
        return json
    }

    fun forecast(p: SharedPreferences): Forecast? = p.getString("fc_last", null)?.let { Forecast.parse(JSONObject(it)) }

    /** (alert?, text, short text) for the worst forecast hour in the next 24 h, or the [station] reading when that is worse. */
    fun outlookText(f: Forecast, now: Int, station: Int?, threshold: Int = ALERT_AQI): Triple<Boolean, String, String> {
        val peak = (now until minOf(now + 24, f.aqi.size)).maxBy { f.aqi[it] ?: -1 }
        val peakAqi = f.aqi[peak] ?: -1
        val alert = maxOf(peakAqi, station ?: 0) >= threshold
        val mark = if (alert) "⚠ " else ""
        val lead = if (alert) "⚠ " else "Next 24 h peak: "
        if (station != null && station >= peakAqi) return Triple(alert, "${lead}AQI $station now", "$mark$station now")
        val hour = f.hours[peak].substring(11)
        val day = if (f.hours[peak].take(10) != f.hours[now].take(10)) "tomorrow " else ""
        val dust = f.dust[peak]?.let { " · dust ${it.roundToInt()} µg/m³" } ?: ""
        return Triple(alert, "${lead}AQI $peakAqi at $day$hour$dust", "$mark$peakAqi $hour")
    }

    /** Today's outlook with a [width]×[height] chart drawn in [fg]; null without a forecast for today. */
    fun outlook(p: SharedPreferences, width: Int, height: Int, fg: Int): Outlook? {
        val f = forecast(p) ?: return null
        val now = f.nowIndex(System.currentTimeMillis()).takeIf { it >= 0 } ?: return null
        val station = outdoor(p)?.aqi
        val (alert, text, short) = outlookText(f, now, station, alertAqi(p))
        return Outlook(alert, text, short, chart(f, now, station, alertAqi(p), width, height, fg))
    }

    /** Hourly AQI today and tomorrow as bars in band colours: past hours faded, dashed [threshold] line, line + dot = now/station. */
    private fun chart(f: Forecast, now: Int, station: Int?, threshold: Int, w: Int, h: Int, fg: Int): Bitmap {
        val bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bmp)
        val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { textSize = h / 8f; strokeWidth = h / 80f }
        val plotH = h - paint.textSize * 1.3f
        val top = (f.aqi.filterNotNull() + listOfNotNull(station) + threshold).max() * 1.15f
        fun y(aqi: Int) = plotH * (1 - aqi / top)
        val slot = w.toFloat() / f.aqi.size
        f.aqi.forEachIndexed { i, a ->
            if (a == null) return@forEachIndexed
            paint.color = color(a)
            paint.alpha = if (i < now) 90 else 255
            canvas.drawRect(i * slot + slot * 0.12f, y(a), (i + 1) * slot - slot * 0.12f, plotH, paint)
        }
        paint.color = fg
        paint.pathEffect = DashPathEffect(floatArrayOf(h / 25f, h / 40f), 0f)
        canvas.drawLine(0f, y(threshold), w.toFloat(), y(threshold), paint)
        // Midnight between today and tomorrow
        for (i in 1 until f.hours.size) if (f.hours[i].endsWith("T00:00")) canvas.drawLine(i * slot, 0f, i * slot, plotH, paint)
        paint.pathEffect = null
        canvas.drawText("$threshold", 0f, y(threshold) - paint.strokeWidth * 2, paint)
        val x = (now + 0.5f) * slot
        canvas.drawLine(x, 0f, x, plotH, paint)
        if (station != null) canvas.drawCircle(x, y(station), slot * 0.4f, paint)
        paint.textAlign = Paint.Align.CENTER
        val half = paint.measureText("00") / 2 // keeps the first label inside the bitmap
        for (i in f.hours.indices step 6) canvas.drawText(f.hours[i].substring(11, 13), maxOf((i + 0.5f) * slot, half), h - paint.descent(), paint)
        return bmp
    }

    fun outdoor(p: SharedPreferences): Reading? = p.getString("last", null)?.let { Reading.outdoor(JSONObject(it)) }

    fun indoor(p: SharedPreferences): Reading? = p.getString("in_last", null)?.let { Reading.indoor(JSONObject(it), p.getBoolean("pms_fix", true)) }

    private fun widgetIds(ctx: Context): IntArray {
        val mgr = AppWidgetManager.getInstance(ctx)
        return listOf(Widget1x1::class.java, Widget2x1::class.java, Widget3x2::class.java)
            .flatMap { mgr.getAppWidgetIds(ComponentName(ctx, it)).asList() }.toIntArray()
    }

    /** False when nothing shows the data; polling then stops to save data and battery. */
    fun inUse(ctx: Context, p: SharedPreferences) = widgetIds(ctx).isNotEmpty() || p.getBoolean("notify", false)

    /** Optionally fetches, then redraws widgets + notification and arms the next alarm. Blocks: call off the main thread. */
    fun update(ctx: Context, fetch: Boolean) {
        val p = prefs(ctx)
        if (fetch) fetch(ctx, p)
        render(ctx, p)
        schedule(ctx, p)
    }

    private fun fetch(ctx: Context, p: SharedPreferences) {
        val modes = widgetIds(ctx).map { mode(p, it) } + if (p.getBoolean("notify", false)) listOf("both") else emptyList()
        // Only poll sources on screen, to spare the IQAir quota; with nothing on screen (testing from the app) poll all
        fun wanted(source: String) = modes.isEmpty() || modes.any { shows(it, source) }
        val edit = p.edit().putLong("tried", System.currentTimeMillis())
        val key = p.getString("key", "")!!
        val city = p.getString("city", "")!!
        if (key.isNotEmpty() && city.isNotEmpty() && wanted("out")) store(edit, "out") {
            val country = p.getString("country", "")!!
            api("city", key, "city" to city, "state" to p.getString("state", "")!!, "country" to country)
                .getJSONObject("data").also { Reading.outdoor(it) } // reject malformed data before caching it
        }
        val channel = p.getString("channel", "")!!
        if (channel.isNotEmpty() && wanted("in")) store(edit, "in") { thingSpeak(channel) }
        edit.commit()
        // Forecast at the station's coordinates (stored just above); it changes at most hourly, so refresh half-hourly
        val coordinates = p.getString("last", null)?.let { JSONObject(it).optJSONObject("location")?.optJSONArray("coordinates") }
        if (coordinates != null && wanted("out") && System.currentTimeMillis() - p.getLong("fc_at", 0) >= 30 * 60_000L) {
            p.edit().also { e -> store(e, "fc") { openMeteo(coordinates.getDouble(1), coordinates.getDouble(0)) } }.commit()
        }
    }

    /** Caches what [get] returns for [source], or records why it failed while keeping the last good reading. */
    private fun store(edit: SharedPreferences.Editor, source: String, get: () -> JSONObject) {
        val pre = prefix(source)
        try {
            edit.putString(pre + "last", get().toString()).putLong(pre + "at", System.currentTimeMillis()).remove(pre + "error")
        } catch (e: UnknownHostException) {
            edit.putString(pre + "error", "offline")
        } catch (e: Exception) {
            edit.putString(pre + "error", e.message ?: e.javaClass.simpleName)
        }
    }

    /** "⚠ reason" when a source shown in [mode] failed, else when it last updated. */
    private fun status(ctx: Context, p: SharedPreferences, mode: String): String {
        val sources = listOf("in", "out").filter { shows(mode, it) }
        val errors = sources.mapNotNull { s -> p.getString(prefix(s) + "error", null)?.let { if (s == "in") "indoor: $it" else it } }
        if (errors.isNotEmpty()) return "⚠ " + errors.joinToString("; ")
        val at = sources.maxOf { p.getLong(prefix(it) + "at", 0) }
        return if (at == 0L) "" else "Updated " + DateFormat.getTimeFormat(ctx).format(Date(at))
    }

    private fun render(ctx: Context, p: SharedPreferences) {
        val outdoor = "Outdoor" to outdoor(p)
        val indoor = "Indoor" to indoor(p)
        // One bitmap for every alert view: RemoteViews parcels a shared bitmap once
        val alert = outlook(p, 480, 160, Color.WHITE)?.takeIf { it.alert }
        val mgr = AppWidgetManager.getInstance(ctx)
        widgetIds(ctx).groupBy { mode(p, it) }.forEach { (mode, ids) ->
            val panels = when (mode) {
                "both" -> listOf(indoor, outdoor)
                "in" -> listOf(indoor)
                else -> listOf(outdoor)
            }
            val layouts = if (mode == "both") listOf(R.layout.widget_small_both, R.layout.widget_wide_both, R.layout.widget_large_both)
            else listOf(R.layout.widget_small, R.layout.widget_wide, R.layout.widget_large)
            val status = status(ctx, p, mode)
            val warn = alert?.takeIf { shows(mode, "out") }
            val now = listOf(outdoor.second?.let { "${it.place} ${it.aqi} now" }, indoor.second?.takeIf { mode == "both" }?.let { "Indoor ${it.aqi}" }, status)
            fun big(layout: Int) = if (warn != null) alertWidget(ctx, warn, now.filterNot { it.isNullOrEmpty() }.joinToString(" · "))
            else widget(ctx, layout, panels, status, null)
            // The launcher picks the largest layout that fits each widget's current size
            mgr.updateAppWidget(ids.toIntArray(), RemoteViews(mapOf(
                SizeF(40f, 40f) to widget(ctx, layouts[0], panels, status, warn),
                SizeF(110f, 40f) to big(layouts[1]),
                SizeF(180f, 100f) to big(layouts[2]),
            )))
        }
        notification(ctx, p, outdoor.second, indoor.second, alert)
        alarms(ctx, p, alert, indoor.second?.co2)
    }

    /** Vibrating alarms: once (with a tone) when the dust warning starts, once when CO₂ passes CO2_ALARM. */
    private fun alarms(ctx: Context, p: SharedPreferences, dust: Outlook?, co2: Int?) {
        val nm = ctx.getSystemService(NotificationManager::class.java)
        val edit = p.edit()
        // Latches re-arm only once the warning has cleared, so a long dust day or stuffy evening alarms once.
        // A muted alarm leaves its latch open, so it still goes off after the snooze if the warning lasts.
        val snoozed = System.currentTimeMillis() < snoozedUntil(p)
        when {
            dust == null -> edit.putBoolean("dust_alarmed", false)
            !p.getBoolean("dust_alarmed", false) && !snoozed && p.getBoolean("dust_alarm", true) -> {
                alarm(ctx, nm, "dust", "Dust warning", DUST_ALARM_ID, dust.text, tone = true, vibrate = true, Notification.CATEGORY_ALARM)
                edit.putBoolean("dust_alarmed", true)
            }
        }
        when {
            co2 == null -> {}
            co2 < CO2_REARM -> edit.putBoolean("co2_alarmed", false)
            // Do Not Disturb holds it back like the night rule: it goes off once DND ends if CO₂ is still high
            co2 >= CO2_ALARM && !p.getBoolean("co2_alarmed", false) && !snoozed && p.getBoolean("co2_alarm", true) &&
                !dnd(nm) && co2AlarmAllowed(LocalTime.now().hour, screenOn(ctx)) -> {
                val vibrate = p.getBoolean("co2_vibrate", true)
                alarm(
                    ctx, nm, if (vibrate) "co2" else "co2_silent", "Indoor CO₂ warning", CO2_ALARM_ID,
                    "Indoor CO₂ $co2 ppm: open a window or ventilate", tone = false, vibrate, Notification.CATEGORY_STATUS,
                )
                edit.putBoolean("co2_alarmed", true)
            }
        }
        edit.apply()
    }

    fun snoozedUntil(p: SharedPreferences) = p.getLong("snooze_until", 0)

    /** Mutes both alarms for [hours] (0 resumes) and clears any alarm still showing. */
    fun snooze(ctx: Context, hours: Int) {
        prefs(ctx).edit().putLong("snooze_until", if (hours == 0) 0 else System.currentTimeMillis() + hours * 3_600_000L).apply()
        if (hours > 0) ctx.getSystemService(NotificationManager::class.java).apply { cancel(DUST_ALARM_ID); cancel(CO2_ALARM_ID) }
    }

    /** True while Do Not Disturb is on in any mode. */
    private fun dnd(nm: NotificationManager) =
        nm.currentInterruptionFilter.let { it != NotificationManager.INTERRUPTION_FILTER_ALL && it != NotificationManager.INTERRUPTION_FILTER_UNKNOWN }

    // A channel's sound and vibration are fixed once created, so each combination gets its own channel id.
    // CATEGORY_ALARM lets the dust warning through DND's "alarms" exception; the CO₂ alarm uses a category DND holds back.
    private fun alarm(
        ctx: Context, nm: NotificationManager, channel: String, name: String, id: Int, text: String,
        tone: Boolean, vibrate: Boolean, category: String,
    ) {
        nm.createNotificationChannel(NotificationChannel(channel, name, NotificationManager.IMPORTANCE_HIGH).apply {
            if (!tone) setSound(null, null) // high importance otherwise plays the default notification tone
            enableVibration(vibrate)
            if (vibrate) vibrationPattern = longArrayOf(0, 400, 200, 400, 200, 800)
        })
        nm.notify(id, Notification.Builder(ctx, channel)
            .setSmallIcon(android.R.drawable.stat_sys_warning)
            .setContentTitle(name)
            .setContentText(text)
            .setCategory(category)
            .setVisibility(Notification.VISIBILITY_PUBLIC)
            .setAutoCancel(true)
            .setContentIntent(openApp(ctx))
            .build())
    }

    /** Wide and large widgets while an alert is on: the warning, today's chart and the readings now. Tap opens the app. */
    private fun alertWidget(ctx: Context, o: Outlook, footer: String) = RemoteViews(ctx.packageName, R.layout.widget_alert).apply {
        setInt(R.id.bg, "setColorFilter", 0xFF202124.toInt())
        setTextViewText(R.id.label, o.text)
        setImageViewBitmap(R.id.chart, o.chart)
        setContentDescription(R.id.chart, "Today's hourly AQI forecast. ${o.text}")
        setTextViewText(R.id.time, footer)
        setOnClickPendingIntent(R.id.root, openApp(ctx))
    }

    // [panels] pairs a name shown before the first reading with the reading. Setters for views a layout
    // doesn't have are skipped by RemoteViews. With [warn], the 1×1 swaps its weather line for the warning.
    private fun widget(ctx: Context, layout: Int, panels: List<Pair<String, Reading?>>, status: String, warn: Outlook?) =
        RemoteViews(ctx.packageName, layout).apply {
            panels.forEachIndexed { i, (name, r) ->
                val v = PANELS[i]
                setInt(v.bg, "setColorFilter", r?.let { color(it.aqi) } ?: Color.LTGRAY)
                val fg = textColor(r?.aqi ?: 0)
                for (id in intArrayOf(v.aqi, v.unit, v.label, v.place, v.weather, v.detail, R.id.time)) setTextColor(id, fg)
                setTextViewText(v.aqi, r?.aqi?.toString() ?: "--")
                setTextViewText(v.label, r?.let { label(it.aqi) } ?: "Tap to set up")
                setTextViewText(v.place, r?.place ?: name)
                setTextViewText(v.weather, r?.let { weather(it) } ?: "")
                setTextViewText(v.detail, r?.detail ?: "")
            }
            setTextViewText(R.id.time, status)
            if (warn != null && layout == R.layout.widget_small) setTextViewText(R.id.weather, warn.short)
            // During an alert a tap opens the app's warning and chart
            setOnClickPendingIntent(R.id.root, if (warn != null || panels.all { it.second == null }) openApp(ctx) else refreshIntent(ctx))
        }

    private fun notification(ctx: Context, p: SharedPreferences, outdoor: Reading?, indoor: Reading?, alert: Outlook?) {
        val nm = ctx.getSystemService(NotificationManager::class.java)
        if (!p.getBoolean("notify", false)) {
            nm.cancel(NOTIFICATION_ID)
            return
        }
        // Default importance without sound: One UI can hide "silent" notifications from the lock screen and AOD
        nm.createNotificationChannel(NotificationChannel(CHANNEL, "Air quality on lock screen", NotificationManager.IMPORTANCE_DEFAULT).apply {
            setSound(null, null)
            enableVibration(false)
            setShowBadge(false)
            lockscreenVisibility = Notification.VISIBILITY_PUBLIC
        })
        val main = outdoor ?: indoor
        val number = main?.aqi?.toString() ?: "--"
        val text = listOf(alert?.text, main?.let { weather(it) }, indoor?.takeIf { outdoor != null }?.let { "Indoor AQI ${it.aqi}" }, status(ctx, p, "both"))
        val notification = Notification.Builder(ctx, CHANNEL)
            .setSmallIcon(badge(number, null, Color.WHITE)) // the number itself is the status bar / AOD icon
            .setLargeIcon(badge(number, main?.let { color(it.aqi) } ?: Color.LTGRAY, textColor(main?.aqi ?: 0)))
            .setContentTitle(main?.let { "${it.place} AQI ${it.aqi} · ${label(it.aqi)}" } ?: "IQAir widget: tap to set up")
            .setContentText(text.filterNot { it.isNullOrEmpty() }.joinToString(" · "))
            .setColor(main?.let { color(it.aqi) } ?: Color.GRAY)
            .setShowWhen(false)
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setVisibility(Notification.VISIBILITY_PUBLIC)
            .setCategory(Notification.CATEGORY_STATUS)
            .setContentIntent(openApp(ctx))
            .build()
        nm.notify(NOTIFICATION_ID, notification)
    }

    /** [text] drawn as an icon, on a filled circle when [bg] is set. */
    private fun badge(text: String, bg: Int?, fg: Int): Icon {
        val bmp = Bitmap.createBitmap(96, 96, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bmp)
        val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { typeface = Typeface.DEFAULT_BOLD; textAlign = Paint.Align.CENTER }
        if (bg != null) canvas.drawCircle(48f, 48f, 48f, paint.apply { color = bg })
        paint.color = fg
        paint.textSize = 80f
        paint.textSize = min(80f, 80f * (if (bg == null) 94 else 74) / paint.measureText(text))
        canvas.drawText(text, 48f, 48f - (paint.descent() + paint.ascent()) / 2, paint)
        return Icon.createWithBitmap(bmp)
    }

    private fun schedule(ctx: Context, p: SharedPreferences) {
        val alarms = ctx.getSystemService(AlarmManager::class.java)
        val pi = refreshIntent(ctx)
        if (!inUse(ctx, p)) {
            alarms.cancel(pi)
            return
        }
        val at = maxOf(p.getLong("tried", 0) + intervalMs(ctx, p), System.currentTimeMillis() + 10_000)
        // Wake-up + allow-while-idle so the lock screen / AOD number keeps updating with the screen off
        if (alarms.canScheduleExactAlarms()) {
            alarms.setExactAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, at, pi)
        } else {
            alarms.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, at, pi)
        }
    }

    private fun refreshIntent(ctx: Context): PendingIntent = PendingIntent.getBroadcast(
        ctx, 0, Intent(ctx, UpdateReceiver::class.java).setAction(REFRESH), PendingIntent.FLAG_IMMUTABLE,
    )

    private fun openApp(ctx: Context): PendingIntent = PendingIntent.getActivity(
        ctx, 0, Intent(ctx, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE,
    )
}
