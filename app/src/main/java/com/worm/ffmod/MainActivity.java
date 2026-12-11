package com.worm.ffmod;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.Toast;

public class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);

        LinearLayout ll = new LinearLayout(this);
        ll.setOrientation(LinearLayout.VERTICAL);
        ll.setPadding(40, 160, 40, 40);

        Button perm = new Button(this);
        perm.setText("1) صلاحية Overlay");
        perm.setOnClickListener(v -> {
            if (!Settings.canDrawOverlays(this)) {
                startActivity(new Intent(
                        Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:" + getPackageName())));
            } else {
                Toast.makeText(this, "موجودة", Toast.LENGTH_SHORT).show();
            }
        });

        Button root = new Button(this);
        root.setText("2) فحص Root");
        root.setOnClickListener(v -> {
            try {
                Process p = Runtime.getRuntime().exec(new String[]{"su", "-c", "id"});
                int code = p.waitFor();
                Toast.makeText(this, code == 0 ? "Root OK" : "No Root",
                        Toast.LENGTH_LONG).show();
            } catch (Exception e) {
                Toast.makeText(this, "Fail", Toast.LENGTH_LONG).show();
            }
        });

        Button start = new Button(this);
        start.setText("3) تشغيل القائمة");
        start.setOnClickListener(v -> {
            if (!Settings.canDrawOverlays(this)) {
                Toast.makeText(this, "امنح الصلاحية", Toast.LENGTH_SHORT).show();
                return;
            }
            Intent i = new Intent(this, OverlayService.class);
            if (Build.VERSION.SDK_INT >= 26) startForegroundService(i);
            else startService(i);
            finish();
        });

        ll.addView(perm);
        ll.addView(root);
        ll.addView(start);
        setContentView(ll);
    }
}
