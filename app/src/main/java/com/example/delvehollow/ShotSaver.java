package com.example.delvehollow;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Ab 2.36: Legt einen Screenshot der Welt zu den Bildern des Geräts, Album "Delvehollow". Aufgerufen aus dem nativen Code
 * (Game::shotToDevice); kopiert wird in einem eigenen Thread. Ab Android 10 geht das ohne Berechtigung. Davor landet das Bild
 * im Bilder-Ordner der App (Android/data/.../files/Pictures).
 */
public class ShotSaver {
    public static void save(final Context c, final String path, final String name) {
        final Context app = c.getApplicationContext();
        new Thread(new Runnable() { @Override public void run() {
            try {
                if (Build.VERSION.SDK_INT >= 29) toGallery(app, path, name);
                else {
                    File dir = app.getExternalFilesDir(Environment.DIRECTORY_PICTURES);
                    if (dir != null) try (OutputStream out = new FileOutputStream(new File(dir, name))) { copy(path, out); }
                }
            } catch (Exception ignored) {  // das Bild liegt weiter in der Galerie des Spiels
            }
        } }).start();
    }

    private static void toGallery(Context c, String path, String name) throws java.io.IOException {
        ContentResolver r = c.getContentResolver();
        ContentValues v = new ContentValues();
        v.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
        v.put(MediaStore.MediaColumns.MIME_TYPE, "image/png");
        v.put(MediaStore.MediaColumns.RELATIVE_PATH, Environment.DIRECTORY_PICTURES + "/Delvehollow");
        v.put(MediaStore.MediaColumns.IS_PENDING, 1);
        Uri u = r.insert(MediaStore.Images.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), v);
        if (u == null) return;
        try (OutputStream out = r.openOutputStream(u, "w")) {
            if (out == null) throw new java.io.IOException("kein Ziel");
            copy(path, out);
        } catch (java.io.IOException e) {
            r.delete(u, null, null);
            throw e;
        }
        v.clear();
        v.put(MediaStore.MediaColumns.IS_PENDING, 0);
        r.update(u, v, null, null);
    }

    private static void copy(String path, OutputStream out) throws java.io.IOException {
        try (InputStream in = new FileInputStream(new File(path))) {
            byte[] b = new byte[64 * 1024];
            int n;
            while ((n = in.read(b)) > 0) out.write(b, 0, n);
        }
    }
}
