package cn.jieguo.mobile;

import android.app.Activity;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.os.Bundle;
import android.view.*;
import android.webkit.*;
import android.widget.FrameLayout;
import java.io.*;
import java.nio.charset.StandardCharsets;

public final class Main extends Activity {
    private static final String ROOT="https://board.invalid/";
    private WebView browser;
    private final Bridge bridge=new Bridge();

    public final class Bridge {
        private long room;
        private SQLiteDatabase db;
        private boolean closed;
        private SQLiteDatabase store() {
            if (db==null) {
                db=openOrCreateDatabase("journey.sqlite",MODE_PRIVATE,null);
                db.execSQL("CREATE TABLE IF NOT EXISTS saves (slot INTEGER PRIMARY KEY, state TEXT NOT NULL)");
            }
            return db;
        }
        @JavascriptInterface public synchronized String read() {
            if(closed) return null;
            try(Cursor c=store().rawQuery("SELECT state FROM saves WHERE slot=1",null)){
                return c.moveToFirst()?c.getString(0):null;
            }
        }
        // All progress, inventory and the pending board form one atomic save.
        @JavascriptInterface public synchronized boolean write(String state) {
            if(closed || state==null || state.length()>200000) return false;
            ContentValues v=new ContentValues();
            v.put("slot",1); v.put("state",state);
            return store().replace("saves",null,v)==1;
        }
        @JavascriptInterface public synchronized String start(int level) {
            if(closed || level<0 || level>=48) return null;
            try(InputStream stream=getAssets().open("levels/"+level+".json")){
                ByteArrayOutputStream out=new ByteArrayOutputStream();
                byte[] buf=new byte[8192];
                for(int n;(n=stream.read(buf))!=-1;) out.write(buf,0,n);
                String json=new String(out.toByteArray(),StandardCharsets.UTF_8);
                Engine.close(room);
                room=Engine.open(json);
                return room==0 ? null : json;
            } catch(IOException e){return null;}
        }
        @JavascriptInterface public synchronized int move(int index) {return Engine.play(room,index);}
        @JavascriptInterface public void tick() {
            browser.post(()->browser.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY));
        }
        @JavascriptInterface public void leave() { runOnUiThread(()->moveTaskToBack(true)); }
        synchronized void shutdown(){
            closed=true;
            if(room!=0) Engine.close(room);
            room=0;
            if(db!=null)db.close();
        }
    }
    @Override public void onCreate(Bundle saved) {
        super.onCreate(saved);
        FrameLayout shell=new FrameLayout(this);
        shell.setBackgroundColor(0xfff9f6ec);
        browser=new WebView(this);
        browser.setBackgroundColor(0xfff9f6ec);
        shell.addView(browser,new FrameLayout.LayoutParams(-1,-1));
        getWindow().setStatusBarColor(0xfff9f6ec);
        getWindow().setNavigationBarColor(0xfff9f6ec);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        if (android.os.Build.VERSION.SDK_INT>=35) {
            shell.setOnApplyWindowInsetsListener((v,insets)->{
                android.graphics.Insets i=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                v.setPadding(i.left,i.top,i.right,i.bottom);
                return insets;
            });
        }
        setContentView(shell);
        WebSettings s=browser.getSettings();
        s.setJavaScriptEnabled(true);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setBlockNetworkLoads(true);
        browser.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView view,WebResourceRequest request){return true;}
            @Override public WebResourceResponse shouldInterceptRequest(WebView view,WebResourceRequest request){
                String url=request.getUrl().toString();
                if (url.startsWith(ROOT)) {
                    String name=url.substring(ROOT.length());
                    if(name.matches("(type/)?[A-Za-z0-9_-]+[.](html|css|js|svg|ttf)")){
                        String mime=name.endsWith(".js")?"application/javascript":name.endsWith(".css")?"text/css":
                            name.endsWith(".svg")?"image/svg+xml":name.endsWith(".ttf")?"font/ttf":"text/html";
                        try {return new WebResourceResponse(mime,name.endsWith(".ttf")?null:"UTF-8",getAssets().open(name));}
                        catch(IOException ignored){}
                    }
                }
                return new WebResourceResponse("text/plain","UTF-8",null);
            }
        });
        browser.addJavascriptInterface(bridge,"Phone");
        browser.loadUrl(ROOT+"index.html");
    }
    @Override public void onBackPressed(){browser.evaluateJavascript("window.goBack && goBack()",null);}
    @Override public void onPause(){
        browser.evaluateJavascript("window.suspendGame && suspendGame()",null);
        browser.onPause();
        super.onPause();
    }
    @Override public void onResume(){super.onResume();browser.onResume();}
    @Override public void onDestroy(){
        browser.removeJavascriptInterface("Phone");
        browser.destroy();
        bridge.shutdown();
        super.onDestroy();
    }
}
