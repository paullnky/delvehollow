package com.example.delvehollow;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Ab 2.06: Welt exportieren und importieren.
 *
 * Unsichtbare Zwischen-Activity für den Dateiauswahldialog von Android. Der native Teil (Game::worldXferStart) startet sie
 * mit drei Angaben:
 *   mode  "export" oder "import"
 *   path  Datei im App-Ordner (Export: die fertig gepackte Welt; Import: hierhin wird die gewählte Datei kopiert)
 *   name  Vorschlag für den Dateinamen (nur beim Export)
 * Ist die Datei kopiert (oder abgebrochen), steht in path + ".status" ein Wort: "ok", "fail" oder "cancel". Das liest der
 * native Teil im nächsten Bild und macht weiter (Hinweis anzeigen bzw. die Welt in einen freien Platz entpacken).
 */
public class WorldFileActivity extends Activity {
    private static final int REQ = 2060;
    private String mode, path;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        mode = getIntent().getStringExtra("mode");
        path = getIntent().getStringExtra("path");
        if (saved != null) {  // nach einem Neustart der Activity läuft der Dialog schon
            mode = saved.getString("mode", mode);
            path = saved.getString("path", path);
            return;
        }
        if (mode == null || path == null) { finish(); return; }
        Intent i;
        if ("export".equals(mode)) {
            i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("application/octet-stream");
            String name = getIntent().getStringExtra("name");
            i.putExtra(Intent.EXTRA_TITLE, name != null ? name : "welt.dvw");
        } else {
            i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
        }
        try {
            startActivityForResult(i, REQ);
        } catch (Exception e) {
            status("fail");
            finish();
        }
    }

    @Override
    protected void onSaveInstanceState(Bundle out) {
        super.onSaveInstanceState(out);
        out.putString("mode", mode);
        out.putString("path", path);
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req != REQ) return;
        Uri uri = (res == RESULT_OK && data != null) ? data.getData() : null;
        if (uri == null) { status("cancel"); finish(); return; }
        boolean ok = false;
        try {
            if ("export".equals(mode)) {
                try (InputStream in = new FileInputStream(new File(path));
                     OutputStream out = getContentResolver().openOutputStream(uri, "w")) {
                    ok = out != null && copy(in, out);
                }
            } else {
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(new File(path))) {
                    ok = in != null && copy(in, out);
                }
            }
        } catch (Exception e) {
            ok = false;
        }
        status(ok ? "ok" : "fail");
        finish();
    }

    private static boolean copy(InputStream in, OutputStream out) throws java.io.IOException {
        byte[] buf = new byte[64 * 1024];
        long total = 0;
        int n;
        while ((n = in.read(buf)) > 0) {
            out.write(buf, 0, n);
            total += n;
            if (total > 512L * 1024 * 1024) return false;  // mehr als 512 MB ist keine Welt
        }
        out.flush();
        return true;
    }

    private void status(String s) {
        try (FileOutputStream f = new FileOutputStream(new File(path + ".status"))) {
            f.write(s.getBytes("UTF-8"));
        } catch (Exception ignored) {
        }
    }
}
