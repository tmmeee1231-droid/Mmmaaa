package com.worm.ffmod;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.Switch;
import android.widget.TextView;

public class OverlayService extends Service {

    private WindowManager wm;
    private View menuView;
    private EspView espView;

    @Override public IBinder onBind(Intent i) { return null; }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        startForeground(1, buildNotification());
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);

        int type = Build.VERSION.SDK_INT >= 26
                ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY
                : WindowManager.LayoutParams.TYPE_PHONE;

        TextView btn = new TextView(this);
        btn.setText("FF");
        btn.setTextSize(26);
        btn.setTextColor(Color.WHITE);
        btn.setBackgroundColor(0xAA000000);
        btn.setGravity(Gravity.CENTER);

        WindowManager.LayoutParams bp = new WindowManager.LayoutParams(
                120, 120, type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
                PixelFormat.TRANSLUCENT);
        bp.gravity = Gravity.TOP | Gravity.START;
        bp.x = 40;
        bp.y = 200;
        wm.addView(btn, bp);

        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setBackgroundColor(0xE6000000);
        panel.setPadding(24, 24, 24, 24);

        Switch swWall = makeSwitch("Wallhack");
        Switch swAim  = makeSwitch("Headshot");
        Switch swFly  = makeSwitch("Fly");
        Button tp     = new Button(this);
        tp.setText("Teleport");

        panel.addView(swWall);
        panel.addView(swAim);
        panel.addView(swFly);
        panel.addView(tp);

        WindowManager.LayoutParams pp = new WindowManager.LayoutParams(
                650, WindowManager.LayoutParams.WRAP_CONTENT, type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        pp.gravity = Gravity.TOP | Gravity.START;
        pp.x = 60;
        pp.y = 350;

        menuView = panel;
        wm.addView(menuView, pp);
        menuView.setVisibility(View.GONE);

        espView = new EspView(this);
        WindowManager.LayoutParams ep = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.MATCH_PARENT, type,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                PixelFormat.TRANSLUCENT);
        wm.addView(espView, ep);

        btn.setOnTouchListener(new DragTouch(bp));
        btn.setOnClickListener(v ->
                menuView.setVisibility(
                        menuView.getVisibility() == View.GONE ? View.VISIBLE : View.GONE));

        swWall.setOnCheckedChangeListener((b, on) -> {
            NativeBridge.setEsp(on);
            espView.postInvalidateOnAnimation();
        });
        swAim.setOnCheckedChangeListener((b, on) -> NativeBridge.setAimbot(on));
        swFly.setOnCheckedChangeListener((b, on) -> NativeBridge.setFly(on));
        tp.setOnClickListener(v -> NativeBridge.teleportToNearest());

        new Thread(() -> {
            int pid = NativeBridge.findGamePid();
            if (pid > 0) NativeBridge.init(pid);
        }).start();

        return START_STICKY;
    }

    private Switch makeSwitch(String label) {
        Switch s = new Switch(this);
        s.setText(label);
        s.setTextColor(Color.WHITE);
        s.setChecked(false);
        return s;
    }

    private Notification buildNotification() {
        String ch = "ffmod";
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationManager nm = getSystemService(NotificationManager.class);
            nm.createNotificationChannel(
                    new NotificationChannel(ch, "FFMod", NotificationManager.IMPORTANCE_LOW));
        }
        return new Notification.Builder(this, ch)
                .setContentTitle("FFMod")
                .setContentText("running")
                .setSmallIcon(android.R.drawable.ic_menu_manage)
                .build();
    }

    private class DragTouch implements View.OnTouchListener {
        private final WindowManager.LayoutParams p;
        private int sx, sy;
        private float tx, ty;

        DragTouch(WindowManager.LayoutParams p) { this.p = p; }

        @Override
        public boolean onTouch(View v, MotionEvent e) {
            switch (e.getAction()) {
                case MotionEvent.ACTION_DOWN:
                    sx = p.x; sy = p.y;
                    tx = e.getRawX(); ty = e.getRawY();
                    return false;
                case MotionEvent.ACTION_MOVE:
                    p.x = (int) (sx + (e.getRawX() - tx));
                    p.y = (int) (sy + (e.getRawY() - ty));
                    wm.updateViewLayout(v, p);
                    return true;
            }
            return false;
        }
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        NativeBridge.release();
        try {
            if (menuView != null) wm.removeView(menuView);
            if (espView != null) wm.removeView(espView);
        } catch (Exception ignored) {}
    }
}
