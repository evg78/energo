package uz.evg.energo;

import android.app.Activity;
import android.content.ClipData;
import android.content.Intent;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.pdf.PdfDocument;
import android.media.ExifInterface;
import android.net.Uri;
import android.os.Bundle;
import android.provider.MediaStore;
import android.util.Base64;
import android.view.View;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.Toast;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

public class MainActivity extends Activity {
    private static final int REQ_SAVE = 11, REQ_OPEN = 12, REQ_CAMERA = 13, REQ_GALLERY = 14;
    private WebView web;
    private String pendingCb;
    private byte[] pendingBytes;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().setStatusBarColor(0xFF1F3A5F);
        web = new WebView(this);
        web.setBackgroundColor(isDark() ? 0xFF0F141A : 0xFFF2F4F7);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setTextZoom(100);
        web.setWebChromeClient(new WebChromeClient());
        web.addJavascriptInterface(new Bridge(), "Android");
        setContentView(web);
        web.loadUrl("file:///android_asset/index.html");
    }

    private boolean isDark() {
        return (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
    }

    @Override
    public void onConfigurationChanged(Configuration c) {
        super.onConfigurationChanged(c);
        web.evaluateJavascript("window.onSysTheme && window.onSysTheme()", null);
    }

    @Override
    public void onBackPressed() {
        web.evaluateJavascript("window.onBack && window.onBack()", v -> {
            if (!"true".equals(v)) MainActivity.super.onBackPressed();
        });
    }

    private void js(String cb, String arg) {
        if (cb == null) return;
        final String code = "window." + cb + " && window." + cb + "(" + JSONObject.quote(arg) + ")";
        runOnUiThread(() -> web.evaluateJavascript(code, null));
    }

    private void toast(String m) {
        runOnUiThread(() -> Toast.makeText(this, m, Toast.LENGTH_LONG).show());
    }

    private static byte[] readAll(InputStream is) throws Exception {
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        byte[] buf = new byte[16384];
        int n;
        while ((n = is.read(buf)) > 0) bo.write(buf, 0, n);
        return bo.toByteArray();
    }

    private void run(Intent i, int req, String cb) {
        pendingCb = cb;
        try { startActivityForResult(i, req); }
        catch (Exception e) { js(cb, "ERROR:нет подходящего приложения"); }
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        final Uri uri = (res == RESULT_OK && data != null) ? data.getData() : null;
        final String cb = pendingCb;
        final byte[] bytes = pendingBytes;
        pendingCb = null;
        pendingBytes = null;
        if (req == REQ_CAMERA ? res != RESULT_OK : uri == null) { js(cb, "CANCEL"); return; }
        new Thread(() -> {
            try {
                if (req == REQ_SAVE) {
                    if (bytes == null) throw new Exception("данные потеряны, повторите");
                    try (OutputStream os = getContentResolver().openOutputStream(uri, "wt")) { os.write(bytes); }
                    js(cb, "OK");
                } else if (req == REQ_OPEN) {
                    try (InputStream is = getContentResolver().openInputStream(uri)) { js(cb, new String(readAll(is), "UTF-8")); }
                } else {
                    byte[] img;
                    try (InputStream is = req == REQ_CAMERA ? new FileInputStream(cameraFile()) : getContentResolver().openInputStream(uri)) { img = readAll(is); }
                    js(cb, storePhoto(img));
                    if (req == REQ_CAMERA) cameraFile().delete();
                }
            } catch (Exception e) { js(cb, "ERROR:" + e.getMessage()); }
        }).start();
    }

    /* ---------- фото (шильдики) ---------- */
    private File shareDir() { File d = new File(getCacheDir(), "share"); d.mkdirs(); return d; }
    private File cameraFile() { return new File(shareDir(), "camera.jpg"); }
    private File photoFile(String id) {
        File d = new File(getFilesDir(), "photos");
        d.mkdirs();
        return new File(d, id.replaceAll("[^A-Za-z0-9_-]", "") + ".jpg");
    }

    /** Уменьшает снимок до 1400 px, поворачивает по EXIF, сохраняет во внутреннюю память. */
    private String storePhoto(byte[] img) throws Exception {
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(img, 0, img.length, o);
        int big = Math.max(o.outWidth, o.outHeight);
        if (big <= 0) throw new Exception("это не изображение");
        o.inJustDecodeBounds = false;
        o.inSampleSize = 1;
        while (big / (o.inSampleSize * 2) >= 1400) o.inSampleSize *= 2;
        Bitmap b = BitmapFactory.decodeByteArray(img, 0, img.length, o);
        Matrix m = new Matrix();
        float k = Math.min(1f, 1400f / Math.max(b.getWidth(), b.getHeight()));
        m.postScale(k, k);
        try {
            int r = new ExifInterface(new ByteArrayInputStream(img)).getAttributeInt(ExifInterface.TAG_ORIENTATION, 1);
            m.postRotate(r == 6 ? 90 : r == 3 ? 180 : r == 8 ? 270 : 0);
        } catch (Exception ignored) { }
        b = Bitmap.createBitmap(b, 0, 0, b.getWidth(), b.getHeight(), m, true);
        String id = "p" + Long.toString(System.currentTimeMillis(), 36);
        try (FileOutputStream fo = new FileOutputStream(photoFile(id))) { b.compress(Bitmap.CompressFormat.JPEG, 78, fo); }
        return id;
    }

    /* ---------- отправка ---------- */
    private void startShare(Intent i, boolean telegram) {
        if (telegram) {
            for (String pkg : new String[]{"org.telegram.messenger", "org.telegram.messenger.web", "org.thunderdog.challegram"}) {
                try {
                    i.setPackage(pkg);
                    startActivity(i);
                    return;
                } catch (Exception ignored) { }
            }
            i.setPackage(null);
            toast("Telegram не найден — выберите приложение");
        }
        startActivity(Intent.createChooser(i, "Отправить"));
    }

    private void shareBytes(String name, String mime, byte[] data, boolean telegram) throws Exception {
        File f = new File(shareDir(), name.replaceAll("[\\\\/:*?\"<>|]", "_"));
        try (FileOutputStream fo = new FileOutputStream(f)) { fo.write(data); }
        Uri uri = ShareProvider.uri(f);
        runOnUiThread(() -> {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType(mime);
            i.putExtra(Intent.EXTRA_STREAM, uri);
            i.setClipData(ClipData.newRawUri(name, uri));
            i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            startShare(i, telegram);
        });
    }

    private void saveBytes(String name, String mime, byte[] data, String cb) {
        runOnUiThread(() -> {
            pendingBytes = data;
            Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType(mime);
            i.putExtra(Intent.EXTRA_TITLE, name);
            run(i, REQ_SAVE, cb);
        });
    }

    /* ---------- PDF ---------- */
    private class Pdf {
        static final int PW = 595, PH = 842, M = 40;
        final float W = PW - 2 * M;
        final PdfDocument pdf = new PdfDocument();
        PdfDocument.Page page;
        Canvas cv;
        float y;
        int no;
        String footer;

        void newPage() {
            if (page != null) finish();
            page = pdf.startPage(new PdfDocument.PageInfo.Builder(PW, PH, ++no).create());
            cv = page.getCanvas();
            y = M;
        }

        void finish() {
            cv.drawText(footer + "  ·  стр. " + no, M, PH - 20, paint(8, false, 0xFF888888));
            pdf.finishPage(page);
            page = null;
        }

        void need(float h) { if (y + h > PH - M) newPage(); }

        Paint paint(float size, boolean bold, int color) {
            Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
            p.setTextSize(size);
            p.setColor(color);
            p.setTypeface(Typeface.create(Typeface.SANS_SERIF, bold ? Typeface.BOLD : Typeface.NORMAL));
            return p;
        }

        List<String> wrap(String text, Paint p, float width) {
            List<String> out = new ArrayList<>();
            for (String para : text.split("\n")) {
                String line = "";
                for (String w : para.split(" ")) {
                    String t = line.isEmpty() ? w : line + " " + w;
                    if (p.measureText(t) <= width) { line = t; continue; }
                    if (!line.isEmpty()) out.add(line);
                    while (p.measureText(w) > width) {           // слово длиннее строки
                        int n = Math.max(1, p.breakText(w, true, width, null));
                        out.add(w.substring(0, n));
                        w = w.substring(n);
                    }
                    line = w;
                }
                out.add(line);
            }
            return out;
        }

        byte[] build(String json) throws Exception {
            JSONObject r = new JSONObject(json);
            footer = r.optString("footer", "Электрик+");
            newPage();
            Paint title = paint(17, true, 0xFF1F3A5F), sub = paint(10, false, 0xFF555555);
            Paint head = paint(11.5f, true, 0xFFFFFFFF), key = paint(10, false, 0xFF444444), val = paint(10, true, 0xFF111111);
            Paint line = paint(1, false, 0xFFDDDDDD), band = paint(1, false, 0xFF1F3A5F);
            line.setStrokeWidth(0.7f);
            for (String l : wrap(r.optString("title"), title, W)) { cv.drawText(l, M, y + 16, title); y += 22; }
            for (String l : wrap(r.optString("subtitle"), sub, W)) { cv.drawText(l, M, y + 10, sub); y += 14; }
            y += 6;
            JSONObject v = r.optJSONObject("verdict");
            if (v != null) {
                int lvl = v.optInt("level");
                int bg = lvl == 0 ? 0xFFDFF3E6 : lvl == 1 ? 0xFFFFF1D6 : lvl == 2 ? 0xFFFADBD8 : 0xFFE4ECF6;
                Paint vp = paint(13, true, lvl == 0 ? 0xFF1D7A4A : lvl == 1 ? 0xFF9A5A00 : lvl == 2 ? 0xFFB3261E : 0xFF1F3A5F);
                List<String> ls = wrap(v.optString("text"), vp, W - 20);
                float h = ls.size() * 17 + 14;
                cv.drawRect(M, y, M + W, y + h, paint(1, false, bg));
                float yy = y + 20;
                for (String l : ls) { cv.drawText(l, M + 10, yy, vp); yy += 17; }
                y += h + 10;
            }
            JSONArray secs = r.optJSONArray("sections");
            for (int si = 0; secs != null && si < secs.length(); si++) {
                JSONObject s = secs.getJSONObject(si);
                need(50);
                cv.drawRect(M, y, M + W, y + 20, band);
                cv.drawText(s.optString("title"), M + 8, y + 14, head);
                y += 24;
                JSONArray rows = s.optJSONArray("rows");
                float kw = W * (float) s.optDouble("keyWidth", 0.45);
                for (int ri = 0; rows != null && ri < rows.length(); ri++) {
                    JSONArray row = rows.getJSONArray(ri);
                    List<String> a = wrap(row.optString(0), key, kw - 12), b = wrap(row.optString(1), val, W - kw - 4);
                    float h = Math.max(a.size(), b.size()) * 13 + 8;
                    need(h);
                    float yy = y + 13;
                    for (String l : a) { cv.drawText(l, M + 4, yy, key); yy += 13; }
                    yy = y + 13;
                    for (String l : b) { cv.drawText(l, M + kw, yy, val); yy += 13; }
                    y += h;
                    cv.drawLine(M, y - 2, M + W, y - 2, line);
                }
                if (s.has("text")) for (String l : wrap(s.optString("text"), key, W - 8)) { need(14); cv.drawText(l, M + 4, y + 12, key); y += 14; }
                y += 10;
            }
            JSONArray ph = r.optJSONArray("photos");
            for (int i = 0; ph != null && i < ph.length(); i++) {
                Bitmap b = BitmapFactory.decodeFile(photoFile(ph.getString(i)).getPath());
                if (b == null) continue;
                float k = Math.min(W / b.getWidth(), 330f / b.getHeight());
                need(b.getHeight() * k + 10);
                cv.drawBitmap(b, null, new RectF(M, y, M + b.getWidth() * k, y + b.getHeight() * k), new Paint(Paint.FILTER_BITMAP_FLAG));
                y += b.getHeight() * k + 10;
            }
            finish();
            ByteArrayOutputStream bo = new ByteArrayOutputStream();
            pdf.writeTo(bo);
            pdf.close();
            return bo.toByteArray();
        }
    }

    class Bridge {
        @JavascriptInterface public boolean isDark() { return MainActivity.this.isDark(); }

        @JavascriptInterface
        public void setBars(boolean dark) {
            runOnUiThread(() -> {
                getWindow().setNavigationBarColor(dark ? 0xFF151C25 : 0xFFFFFFFF);
                getWindow().getDecorView().setSystemUiVisibility(dark ? 0 : View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
                web.setBackgroundColor(dark ? 0xFF0F141A : 0xFFF2F4F7);
            });
        }

        @JavascriptInterface
        public void fetch(final String url, final String cb) {
            new Thread(() -> {
                String result;
                try {
                    HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
                    c.setConnectTimeout(12000);
                    c.setReadTimeout(15000);
                    c.setRequestProperty("User-Agent", "Mozilla/5.0 (Android) ElektrikPlus/3.0");
                    try (InputStream is = c.getInputStream()) { result = new String(readAll(is), "UTF-8"); }
                } catch (Exception e) { result = "ERROR:" + e.getMessage(); }
                js(cb, result);
            }).start();
        }

        @JavascriptInterface
        public void shareText(final String text, final boolean telegram) {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_SEND);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_TEXT, text);
                startShare(i, telegram);
            });
        }

        /** Файл из base64: отправить (telegram — сразу в Telegram). */
        @JavascriptInterface
        public void shareFile(String name, String mime, String b64, boolean telegram) {
            try { shareBytes(name, mime, Base64.decode(b64, Base64.DEFAULT), telegram); } catch (Exception e) { toast("Ошибка: " + e.getMessage()); }
        }

        @JavascriptInterface
        public void saveFile(String name, String mime, String b64, String cb) { saveBytes(name, mime, Base64.decode(b64, Base64.DEFAULT), cb); }

        @JavascriptInterface
        public void sharePdf(final String json, final String name, final boolean telegram) {
            new Thread(() -> {
                try { shareBytes(name, "application/pdf", new Pdf().build(json), telegram); } catch (Exception e) { toast("Ошибка PDF: " + e.getMessage()); }
            }).start();
        }

        @JavascriptInterface
        public void savePdf(String json, String name, String cb) {
            try { saveBytes(name, "application/pdf", new Pdf().build(json), cb); } catch (Exception e) { js(cb, "ERROR:" + e.getMessage()); }
        }

        @JavascriptInterface
        public void openFile(final String cb) {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                run(i, REQ_OPEN, cb);
            });
        }

        @JavascriptInterface
        public void pickPhoto(final boolean camera, final String cb) {
            runOnUiThread(() -> {
                Intent i;
                if (camera) {
                    Uri u = ShareProvider.uri(cameraFile());
                    i = new Intent(MediaStore.ACTION_IMAGE_CAPTURE);
                    i.putExtra(MediaStore.EXTRA_OUTPUT, u);
                    i.setClipData(ClipData.newRawUri("", u));
                    i.addFlags(Intent.FLAG_GRANT_WRITE_URI_PERMISSION | Intent.FLAG_GRANT_READ_URI_PERMISSION);
                } else {
                    i = new Intent(Intent.ACTION_GET_CONTENT);
                    i.addCategory(Intent.CATEGORY_OPENABLE);
                    i.setType("image/*");
                }
                run(i, camera ? REQ_CAMERA : REQ_GALLERY, cb);
            });
        }

        @JavascriptInterface
        public String getPhoto(String id) {
            try (InputStream is = new FileInputStream(photoFile(id))) { return Base64.encodeToString(readAll(is), Base64.NO_WRAP); } catch (Exception e) { return ""; }
        }

        @JavascriptInterface
        public void putPhoto(String id, String b64) {
            try (FileOutputStream fo = new FileOutputStream(photoFile(id))) { fo.write(Base64.decode(b64, Base64.DEFAULT)); } catch (Exception e) { toast("Фото не записано"); }
        }

        @JavascriptInterface public void delPhoto(String id) { photoFile(id).delete(); }
    }
}
