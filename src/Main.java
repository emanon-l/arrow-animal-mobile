package cn.jieguo.mobile;

import android.app.Activity;
import android.content.Intent;
import android.graphics.BitmapFactory;
import android.net.Uri;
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
    private ValueCallback<Uri[]> selection;

    public final class Bridge {
        private long room;
        private SQLiteDatabase db;
        private boolean closed;
        private SQLiteDatabase store() {
            if (db==null) {
                db=openOrCreateDatabase("journey.sqlite",MODE_PRIVATE,null);
                db.execSQL("CREATE TABLE IF NOT EXISTS saves (slot INTEGER PRIMARY KEY, state TEXT NOT NULL)");
                db.execSQL("CREATE TABLE IF NOT EXISTS designs (slot INTEGER PRIMARY KEY, board TEXT NOT NULL)");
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
        @JavascriptInterface public synchronized boolean openDesign(String canonical) {
            if(closed || canonical==null || canonical.length()>400000)return false;
            long next=Engine.open(canonical);
            if(next==0)return false;
            Engine.close(room);
            room=next;
            return true;
        }
        @JavascriptInterface public synchronized String design(int slot) {
            if(closed || slot<0 || slot>=12)return null;
            try(Cursor c=store().rawQuery("SELECT board FROM designs WHERE slot=?",new String[]{String.valueOf(slot)})){
                return c.moveToFirst()?c.getString(0):null;
            }
        }
        @JavascriptInterface public synchronized boolean keep(int slot,String draft) {
            if(closed || slot<0 || slot>=12 || draft==null || draft.length()>700000)return false;
            if(draft.isEmpty())return store().delete("designs","slot=?",new String[]{String.valueOf(slot)})>0;
            ContentValues v=new ContentValues();
            v.put("slot",slot);v.put("board",draft);
            return store().replace("designs",null,v)==slot;
        }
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
        browser.setWebChromeClient(new WebChromeClient(){
            @Override public boolean onShowFileChooser(WebView view,ValueCallback<Uri[]> next,FileChooserParams params){
                if(selection!=null)selection.onReceiveValue(null);
                selection=next;
                Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                    .setType("image/*").putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"image/jpeg","image/png"});
                try { startActivityForResult(intent,41); }
                catch(android.content.ActivityNotFoundException e){selection.onReceiveValue(null);selection=null;}
                return true;
            }
        });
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
    @Override protected void onActivityResult(int request, int result, Intent data){
        if(request!=41){super.onActivityResult(request,result,data);return;}
        if(selection==null)return;
        Uri uri=result==RESULT_OK && data!=null ? data.getData() : null;
        boolean safe=false;
        if(uri!=null && "content".equals(uri.getScheme())){
            try(InputStream stream=getContentResolver().openInputStream(uri)){
                BitmapFactory.Options options=new BitmapFactory.Options();
                options.inJustDecodeBounds=true;
                BitmapFactory.decodeStream(stream,null,options);
                safe=options.outWidth>0 && options.outHeight>0 &&
                    (long)options.outWidth*options.outHeight<=24000000L &&
                    ("image/jpeg".equals(options.outMimeType)||"image/png".equals(options.outMimeType));
            } catch(IOException | RuntimeException ignored){}
        }
        selection.onReceiveValue(safe ? new Uri[]{uri} : null);
        selection=null;
        if(uri!=null && !safe)browser.evaluateJavascript("say('请选择不超过 2400 万像素的 PNG 或 JPG')",null);
    }
    @Override public void onBackPressed(){browser.evaluateJavascript("window.goBack && goBack()",null);}
    @Override public void onPause(){
        browser.evaluateJavascript("window.suspendGame && suspendGame()",null);
        browser.onPause();
        super.onPause();
    }
    @Override public void onResume(){super.onResume();browser.onResume();}
    @Override public void onDestroy(){
        if(selection!=null){selection.onReceiveValue(null);selection=null;}
        browser.removeJavascriptInterface("Phone");
        browser.destroy();
        bridge.shutdown();
        super.onDestroy();
    }
}
