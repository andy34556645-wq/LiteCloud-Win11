package io.litecloud;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Bundle;
import android.text.InputType;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.EditText;

public final class MainActivity extends Activity {
    private static final String PREFS = "litecloud";
    private WebView webView;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        webView = new WebView(this);
        WebSettings settings = webView.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setDatabaseEnabled(false);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setMediaPlaybackRequiresUserGesture(false);
        webView.setWebViewClient(new WebViewClient());
        webView.setWebChromeClient(new WebChromeClient());
        setContentView(webView);

        String saved = getSharedPreferences(PREFS, MODE_PRIVATE).getString("url", "");
        if (saved.isEmpty()) promptForUrl(); else load(saved);
    }

    private void promptForUrl() {
        EditText input = new EditText(this);
        input.setSingleLine(true);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        input.setHint("https://your-private-host/");
        new AlertDialog.Builder(this)
            .setTitle("LiteCloud host")
            .setMessage("Enter the HTTPS URL of your private LiteCloud host.")
            .setView(input)
            .setCancelable(false)
            .setPositiveButton("Connect", (dialog, which) -> {
                String url = input.getText().toString().trim();
                if (!url.startsWith("https://")) { promptForUrl(); return; }
                getSharedPreferences(PREFS, MODE_PRIVATE).edit().putString("url", url).apply();
                load(url);
            })
            .show();
    }

    private void load(String url) {
        if (!url.startsWith("https://")) { promptForUrl(); return; }
        webView.loadUrl(url);
    }

    @Override
    public void onBackPressed() {
        if (webView.canGoBack()) webView.goBack(); else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        if (webView != null) webView.destroy();
        super.onDestroy();
    }
}
