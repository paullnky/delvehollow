package com.example.delvehollow;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;

/**
 * Ab 2.04: Hält die App am Leben, solange das Handy Gastgeber einer Mehrspieler-Welt ist.
 *
 * Geht der Gastgeber ins Handymenü oder in eine andere App, läuft die Welt im nativen Teil ohne Grafik weiter.
 * Damit Android die App dabei nicht einfriert oder beendet, läuft dieser Vordergrunddienst mit einem Hinweis in der
 * Benachrichtigungsleiste. Er hält außerdem den Prozessor und das WLAN wach. Gestartet und beendet wird er aus dem
 * nativen Code (Game::mpKeepAlive), die Texte kommen von dort (Deutsch oder Englisch je nach Spracheinstellung).
 */
public class HostService extends Service {
    private static final String CHANNEL = "mehrspieler";
    private static final int ID = 2040;
    private PowerManager.WakeLock wake;
    private WifiManager.WifiLock wifi;

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        String title = intent != null ? intent.getStringExtra("title") : null;
        String text = intent != null ? intent.getStringExtra("text") : null;
        String channel = intent != null ? intent.getStringExtra("channel") : null;
        if (title == null) title = "Delvehollow";
        if (text == null) text = "";
        if (channel == null) channel = title;
        try {
            NotificationManager nm = (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
            if (Build.VERSION.SDK_INT >= 26 && nm != null) {
                NotificationChannel ch = new NotificationChannel(CHANNEL, channel, NotificationManager.IMPORTANCE_LOW);
                ch.setShowBadge(false);
                nm.createNotificationChannel(ch);
            }
            Intent open = getPackageManager().getLaunchIntentForPackage(getPackageName());
            PendingIntent pi = open == null ? null
                    : PendingIntent.getActivity(this, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
            Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(this, CHANNEL) : new Notification.Builder(this);
            b.setSmallIcon(R.drawable.ic_stat_host).setContentTitle(title).setContentText(text).setOngoing(true);
            if (pi != null) b.setContentIntent(pi);
            Notification n = b.build();
            if (Build.VERSION.SDK_INT >= 29) startForeground(ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE);
            else startForeground(ID, n);
        } catch (Exception e) {  // z. B. vom System nicht erlaubt: dann ohne Dienst weiter (die Welt läuft im Hintergrund, solange Android es zulässt)
            stopSelf();
            return START_NOT_STICKY;
        }
        try {
            if (wake == null) {
                PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
                if (pm != null) {
                    wake = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "delvehollow:gastgeber");
                    wake.setReferenceCounted(false);
                    wake.acquire(6L * 60L * 60L * 1000L);  // höchstens 6 Stunden am Stück
                }
            }
            if (wifi == null) {
                WifiManager wm = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
                if (wm != null) {
                    wifi = wm.createWifiLock(Build.VERSION.SDK_INT >= 29 ? WifiManager.WIFI_MODE_FULL_LOW_LATENCY : WifiManager.WIFI_MODE_FULL_HIGH_PERF, "delvehollow:gastgeber");
                    wifi.setReferenceCounted(false);
                    wifi.acquire();
                }
            }
        } catch (Exception ignored) {
        }
        return START_NOT_STICKY;
    }

    @Override
    public void onTaskRemoved(Intent rootIntent) {  // App weggewischt: Dienst beenden
        stopSelf();
    }

    @Override
    public void onDestroy() {
        try {
            if (wake != null && wake.isHeld()) wake.release();
            if (wifi != null && wifi.isHeld()) wifi.release();
        } catch (Exception ignored) {
        }
        wake = null;
        wifi = null;
        if (Build.VERSION.SDK_INT >= 24) stopForeground(STOP_FOREGROUND_REMOVE);
        else stopForeground(true);
        super.onDestroy();
    }
}
