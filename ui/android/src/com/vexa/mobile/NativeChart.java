package com.vexa.mobile;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.View;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeChart extends View {
  private JSONArray rows = new JSONArray();
  private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);

  NativeChart(Context c) {
    super(c);
    setContentDescription("Расходы по категориям");
  }

  void set(JSONArray data) {
    rows = data;
    invalidate();
  }

  static int color(JSONObject data, int index) {
    return data.optBoolean("isOther")
        ? NativeTheme.MUTED
        : NativeTheme.SECTORS[Math.min(index, NativeTheme.SECTORS.length - 1)];
  }

  @Override
  protected void onMeasure(int w, int h) {
    int width = MeasureSpec.getSize(w);
    int size = Math.min(width, NativeTheme.dp(getContext(), 278));
    setMeasuredDimension(size, size);
  }

  @Override
  protected void onDraw(Canvas canvas) {
    super.onDraw(canvas);
    RectF bounds = new RectF(0, 0, getWidth(), getHeight());
    for (int i = 0; i < rows.length(); i++) {
      JSONObject d = rows.optJSONObject(i);
      paint.setStyle(Paint.Style.FILL);
      paint.setColor(color(d, i));
      canvas.drawArc(
          bounds,
          (float) d.optDouble("startAngle"),
          (float) d.optDouble("sweepAngle"),
          true,
          paint);
      paint.setStyle(Paint.Style.STROKE);
      paint.setStrokeWidth(getResources().getDisplayMetrics().density * .75f);
      paint.setColor(NativeTheme.PAPER);
      canvas.drawArc(bounds, (float) d.optDouble("startAngle"),
          (float) d.optDouble("sweepAngle"), true, paint);
    }
  }
}
