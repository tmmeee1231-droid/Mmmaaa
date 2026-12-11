package com.worm.ffmod;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.View;

public class EspView extends View {
    private final Paint box = new Paint();
    private final Paint label = new Paint();

    public EspView(Context c) {
        super(c);
        box.setColor(Color.RED);
        box.setStrokeWidth(3f);
        box.setStyle(Paint.Style.STROKE);
        label.setColor(Color.YELLOW);
        label.setTextSize(30f);
    }

    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        if (!NativeBridge.isEspEnabled()) return;

        float[] data = NativeBridge.getEspData(getWidth(), getHeight());
        if (data != null) {
            for (int i = 0; i + 4 < data.length; i += 5) {
                float sx = data[i];
                float sy = data[i + 1];
                float hy = data[i + 2];
                float d  = data[i + 3];
                if (sx < 0 || sy < 0) continue;
                c.drawRect(sx - 40, hy - 10, sx + 40, sy + 120, box);
                c.drawText(String.format("%.0fm", d), sx - 40, hy - 20, label);
            }
        }
        postInvalidateOnAnimation();
    }
}
