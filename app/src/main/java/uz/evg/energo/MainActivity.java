package uz.evg.energo;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import org.json.JSONArray;
import org.json.JSONObject;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.pdf.PdfDocument;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends Activity {
    private static final int REQ_SAVE = 11, REQ_OPEN = 12;
    private WebView web;
    private String pendingContent, pendingCb;
    private byte[] pendingBytes;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        web = new WebView(this);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        web.setWebChromeClient(new WebChromeClient());
        web.addJavascriptInterface(new Bridge(), "Android");
        setContentView(web);
        web.loadUrl("file:///android_asset/index.html");
    }

    @Override
    public void onBackPressed() {
        web.evaluateJavascript("window.onBack && window.onBack()", v -> {
            if (!"true".equals(v)) MainActivity.super.onBackPressed();
        });
    }

    private void js(String cb, String arg) {
        final String code = cb + "(" + JSONObject.quote(arg) + ")";
        runOnUiThread(() -> web.evaluateJavascript(code, null));
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        Uri uri = (res == RESULT_OK && data != null) ? data.getData() : null;
        String cb = pendingCb;
        if (req == REQ_SAVE) {
            final byte[] bytes;
            try { bytes = pendingBytes != null ? pendingBytes : pendingContent.getBytes("UTF-8"); } catch (Exception e) { return; }
            pendingContent = null; pendingBytes = null;
            if (uri == null) { js(cb, "CANCEL"); return; }
            new Thread(() -> {
                try (OutputStream os = getContentResolver().openOutputStream(uri, "wt")) {
                    os.write(bytes);
                    js(cb, "OK");
                } catch (Exception e) { js(cb, "ERROR:" + e.getMessage()); }
            }).start();
        } else if (req == REQ_OPEN) {
            if (uri == null) { js(cb, "CANCEL"); return; }
            new Thread(() -> {
                try (InputStream is = getContentResolver().openInputStream(uri)) {
                    BufferedReader r = new BufferedReader(new InputStreamReader(is, "UTF-8"));
                    StringBuilder sb = new StringBuilder();
                    String line;
                    while ((line = r.readLine()) != null) sb.append(line).append('\n');
                    js(cb, sb.toString());
                } catch (Exception e) { js(cb, "ERROR:" + e.getMessage()); }
            }).start();
        }
    }


    private void toastErr(Exception e) {
        runOnUiThread(() -> android.widget.Toast.makeText(this, "Ошибка: " + e.getMessage(), android.widget.Toast.LENGTH_LONG).show());
    }

    private void startShare(Intent i, boolean telegram) {
        if (telegram) {
            for (String pkg : new String[]{"org.telegram.messenger", "org.telegram.messenger.web", "org.thunderdog.challegram"}) {
                try {
                    getPackageManager().getPackageInfo(pkg, 0);
                    i.setPackage(pkg);
                    startActivity(i);
                    return;
                } catch (Exception ignored) { }
            }
            android.widget.Toast.makeText(this, "Telegram не найден — выберите приложение", android.widget.Toast.LENGTH_SHORT).show();
            i.setPackage(null);
        }
        startActivity(Intent.createChooser(i, "Отправить"));
    }

    private void shareBytes(String name, String mime, byte[] data, boolean telegram) throws Exception {
        File dir = new File(getCacheDir(), "share");
        dir.mkdirs();
        File f = new File(dir, name.replaceAll("[\\\\/:*?\"<>|]", "_"));
        try (FileOutputStream fo = new FileOutputStream(f)) { fo.write(data); }
        Uri uri = Uri.parse("content://" + ShareProvider.AUTH + "/" + Uri.encode(f.getName()));
        runOnUiThread(() -> {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType(mime);
            i.putExtra(Intent.EXTRA_STREAM, uri);
            i.setClipData(android.content.ClipData.newRawUri(name, uri));
            i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            startShare(i, telegram);
        });
    }

    /* ---------- PDF-отчёт ---------- */
    private static final int PW = 595, PH = 842, M = 40;
    private PdfDocument pdf;
    private PdfDocument.Page page;
    private Canvas cv;
    private float y;
    private int pageNo;
    private String footer;

    private void newPage() {
        if (page != null) finishPage();
        pageNo++;
        page = pdf.startPage(new PdfDocument.PageInfo.Builder(PW, PH, pageNo).create());
        cv = page.getCanvas();
        y = M;
    }

    private void finishPage() {
        Paint p = paint(8, false, 0xFF888888);
        cv.drawText(footer + "  ·  стр. " + pageNo, M, PH - 20, p);
        pdf.finishPage(page);
        page = null;
    }

    private void need(float h) { if (y + h > PH - M) newPage(); }

    private Paint paint(float size, boolean bold, int color) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setTextSize(size);
        p.setColor(color);
        p.setTypeface(Typeface.create(Typeface.SANS_SERIF, bold ? Typeface.BOLD : Typeface.NORMAL));
        return p;
    }

    private List<String> wrap(String text, Paint p, float width) {
        List<String> out = new ArrayList<>();
        for (String para : String.valueOf(text).split("\n")) {
            StringBuilder line = new StringBuilder();
            for (String w : para.split(" ")) {
                String t = line.length() == 0 ? w : line + " " + w;
                if (p.measureText(t) <= width || line.length() == 0) { line.setLength(0); line.append(t); }
                else { out.add(line.toString()); line.setLength(0); line.append(w); }
            }
            out.add(line.toString());
        }
        return out;
    }

    private byte[] buildPdf(String json) throws Exception {
        JSONObject r = new JSONObject(json);
        pdf = new PdfDocument();
        page = null; pageNo = 0;
        footer = r.optString("footer", "Расход энергии");
        newPage();
        float W = PW - 2 * M;
        Paint title = paint(17, true, 0xFF1F3A5F), sub = paint(10, false, 0xFF555555);
        Paint head = paint(11.5f, true, Color.WHITE), key = paint(10, false, 0xFF444444), val = paint(10, true, 0xFF111111);
        Paint line = new Paint(); line.setColor(0xFFDDDDDD); line.setStrokeWidth(0.7f);
        Paint band = new Paint(); band.setColor(0xFF1F3A5F);

        for (String l : wrap(r.optString("title"), title, W)) { cv.drawText(l, M, y + 16, title); y += 22; }
        if (r.has("subtitle")) for (String l : wrap(r.optString("subtitle"), sub, W)) { cv.drawText(l, M, y + 10, sub); y += 14; }
        y += 6;

        JSONObject v = r.optJSONObject("verdict");
        if (v != null) {
            int lvl = v.optInt("level");
            int bg = lvl == 0 ? 0xFFDFF3E6 : lvl == 1 ? 0xFFFFF1D6 : 0xFFFADBD8;
            int fg = lvl == 0 ? 0xFF1D7A4A : lvl == 1 ? 0xFF9A5A00 : 0xFFB3261E;
            Paint vp = paint(13, true, fg);
            List<String> ls = wrap(v.optString("text"), vp, W - 20);
            float h = ls.size() * 17 + 14;
            need(h);
            Paint bp = new Paint(); bp.setColor(bg);
            cv.drawRect(M, y, M + W, y + h, bp);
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
            float kw = W * (float) s.optDouble("keyWidth", 0.48);
            for (int ri = 0; rows != null && ri < rows.length(); ri++) {
                JSONArray row = rows.getJSONArray(ri);
                List<String> a = wrap(row.optString(0), key, kw - 8);
                List<String> b = wrap(row.optString(1), val, W - kw - 8);
                float h = Math.max(a.size(), b.size()) * 13 + 8;
                need(h);
                float yy = y + 13;
                for (String l : a) { cv.drawText(l, M + 4, yy, key); yy += 13; }
                yy = y + 13;
                for (String l : b) { cv.drawText(l, M + kw, yy, val); yy += 13; }
                y += h;
                cv.drawLine(M, y - 2, M + W, y - 2, line);
            }
            if (s.has("text")) {
                for (String l : wrap(s.optString("text"), key, W - 8)) { need(14); cv.drawText(l, M + 4, y + 12, key); y += 14; }
            }
            y += 10;
        }
        finishPage();
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        pdf.writeTo(bo);
        pdf.close();
        return bo.toByteArray();
    }

    class Bridge {
        @JavascriptInterface
        public void fetch(final String url, final String cb) {
            new Thread(() -> {
                String result;
                try {
                    HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
                    c.setConnectTimeout(12000);
                    c.setReadTimeout(15000);
                    c.setRequestProperty("User-Agent", "Mozilla/5.0 (Android) Energo/2.0");
                    c.setInstanceFollowRedirects(true);
                    BufferedReader r = new BufferedReader(new InputStreamReader(c.getInputStream(), "UTF-8"));
                    StringBuilder sb = new StringBuilder();
                    String line;
                    while ((line = r.readLine()) != null) sb.append(line).append('\n');
                    r.close();
                    result = sb.toString();
                } catch (Exception e) {
                    result = "ERROR:" + e.getMessage();
                }
                js(cb, result);
            }).start();
        }

        @JavascriptInterface
        public void share(final String text) {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_SEND);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_TEXT, text);
                startActivity(Intent.createChooser(i, "Отправить"));
            });
        }


        /** Отправить текст; telegram=true — сразу в Telegram, если установлен. */
        @JavascriptInterface
        public void shareText(final String text, final boolean telegram) {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_SEND);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_TEXT, text);
                startShare(i, telegram);
            });
        }

        /** Отправить текстовый файл (CSV и т.п.). */
        @JavascriptInterface
        public void shareFile(final String name, final String mime, final String content, final boolean telegram) {
            try { shareBytes(name, mime, content.getBytes("UTF-8"), telegram); }
            catch (Exception e) { toastErr(e); }
        }

        /** Собрать PDF из отчёта (JSON) и отправить. */
        @JavascriptInterface
        public void sharePdf(final String json, final String name, final boolean telegram) {
            new Thread(() -> {
                try { shareBytes(name, "application/pdf", buildPdf(json), telegram); }
                catch (Exception e) { toastErr(e); }
            }).start();
        }

        /** Собрать PDF и сохранить в выбранную папку. */
        @JavascriptInterface
        public void savePdf(final String json, final String name, final String cb) {
            try {
                final byte[] pdf = buildPdf(json);
                runOnUiThread(() -> {
                    pendingBytes = pdf;
                    pendingCb = cb;
                    Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                    i.addCategory(Intent.CATEGORY_OPENABLE);
                    i.setType("application/pdf");
                    i.putExtra(Intent.EXTRA_TITLE, name);
                    startActivityForResult(i, REQ_SAVE);
                });
            } catch (Exception e) { js(cb, "ERROR:" + e.getMessage()); }
        }

        /** Сохранить файл: пользователь сам выбирает папку (Загрузки, Telegram и т.д.). */
        @JavascriptInterface
        public void saveFile(final String name, final String mime, final String content, final String cb) {
            runOnUiThread(() -> {
                pendingContent = content;
                pendingCb = cb;
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType(mime);
                i.putExtra(Intent.EXTRA_TITLE, name);
                startActivityForResult(i, REQ_SAVE);
            });
        }

        @JavascriptInterface
        public void openFile(final String cb) {
            runOnUiThread(() -> {
                pendingCb = cb;
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                startActivityForResult(i, REQ_OPEN);
            });
        }
    }
}
