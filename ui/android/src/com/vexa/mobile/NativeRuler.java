package com.vexa.mobile;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.View;
import android.view.ViewGroup;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.FrameLayout;
import androidx.annotation.NonNull;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.LinearSnapHelper;
import androidx.recyclerview.widget.RecyclerView;
import java.text.NumberFormat;
import java.util.Locale;
import java.util.function.Consumer;

final class NativeRuler extends FrameLayout {
  private final RecyclerView list;
  private final LinearLayoutManager manager;
  private final LinearSnapHelper snap = new LinearSnapHelper();
  private final Consumer<String> picked;
  private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
  private int fine = 50, index;
  private boolean user;

  NativeRuler(Context c, Consumer<String> picked) {
    super(c);
    this.picked = picked;
    setWillNotDraw(false);
    setFocusable(true);
    setContentDescription("Шкала суммы");
    list = new RecyclerView(c);
    manager = new LinearLayoutManager(c, RecyclerView.HORIZONTAL, false);
    list.setLayoutManager(manager);
    list.setOverScrollMode(OVER_SCROLL_NEVER);
    list.setItemAnimator(null);
    list.setClipToPadding(false);
    list.setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO_HIDE_DESCENDANTS);
    list.setAdapter(new Ticks());
    snap.attachToRecyclerView(list);
    addView(list, new FrameLayout.LayoutParams(-1, -1));
    list.addOnScrollListener(
        new RecyclerView.OnScrollListener() {
          @Override
          public void onScrollStateChanged(@NonNull RecyclerView view, int state) {
            if (state == RecyclerView.SCROLL_STATE_DRAGGING) user = true;
            if (state == RecyclerView.SCROLL_STATE_IDLE && user) {
              View cell = snap.findSnapView(manager);
              if (cell != null) {
                index = manager.getPosition(cell);
                user = false;
                emit();
              }
            }
          }
        });
    setAccessibilityDelegate(
        new AccessibilityDelegate() {
          @Override
          public void onInitializeAccessibilityNodeInfo(View host, AccessibilityNodeInfo info) {
            super.onInitializeAccessibilityNodeInfo(host, info);
            info.setClassName("android.widget.SeekBar");
            info.setContentDescription("Шкала суммы, " + amount(index));
            info.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD);
            info.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD);
          }

          @Override
          public boolean performAccessibilityAction(View host, int action, android.os.Bundle args) {
            if (action == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD
                || action == AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD) {
              choose(
                  Math.max(
                      0,
                      Math.min(
                          count() - 1,
                          index
                              + (action == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD ? 1 : -1))));
              return true;
            }
            return super.performAccessibilityAction(host, action, args);
          }
        });
  }

  int count() {
    return 5000 / fine + 190 + 1;
  }

  int amount(int position) {
    int ticks = 5000 / fine;
    return position <= ticks ? position * fine : 5000 + (position - ticks) * 500;
  }

  void step(int value) {
    if (fine == value) return;
    fine = value;
    list.setAdapter(new Ticks());
    index = 0;
  }

  void align(String input) {
    if (user) return;
    double value;
    try {
      value = Double.parseDouble(input.replace(',', '.'));
    } catch (NumberFormatException error) {
      value = 0;
    }
    value = Math.max(0, Math.min(100000, value));
    int target =
        (int) Math.round(value <= 5000 ? value / fine : 5000 / fine + (value - 5000) / 500);
    if (target == index) return;
    index = target;
    position();
  }

  private void position() {
    manager.scrollToPositionWithOffset(index, 0);
  }

  private void emit() {
    picked.accept(String.valueOf(amount(index)));
    sendAccessibilityEvent(android.view.accessibility.AccessibilityEvent.TYPE_VIEW_SELECTED);
  }

  private void choose(int target) {
    user = false;
    index = target;
    position();
    emit();
  }

  @Override
  protected void onSizeChanged(int w, int h, int oldw, int oldh) {
    super.onSizeChanged(w, h, oldw, oldh);
    int padding = Math.max(0, (w - NativeTheme.dp(getContext(), 14)) / 2);
    list.setPadding(padding, 0, padding, 0);
    position();
  }

  @Override
  protected void dispatchDraw(Canvas canvas) {
    super.dispatchDraw(canvas);
    float scale = getResources().getDisplayMetrics().density;
    paint.setTypeface(NativeTheme.font(getContext(), "Cousine", false));
    paint.setTextSize(11 * scale);
    paint.setTextAlign(Paint.Align.CENTER);
    paint.setColor(NativeTheme.MUTED);
    for (int i = 0; i < list.getChildCount(); i++) {
      View child = list.getChildAt(i);
      int position = manager.getPosition(child);
      if (position >= 0 && position % 10 == 0)
        canvas.drawText(
            NumberFormat.getIntegerInstance(Locale.forLanguageTag("ru-RU"))
                .format(amount(position)),
            child.getX() + child.getWidth() / 2f,
            40 * scale,
            paint);
    }
    paint.setColor(NativeTheme.ACCENT);
    canvas.drawRect(
        getWidth() / 2f - NativeTheme.dp(getContext(), 1),
        0,
        getWidth() / 2f + NativeTheme.dp(getContext(), 1),
        NativeTheme.dp(getContext(), 28),
        paint);
  }

  @Override
  public boolean onKeyDown(int keyCode, android.view.KeyEvent event) {
    if (keyCode == android.view.KeyEvent.KEYCODE_DPAD_LEFT
        || keyCode == android.view.KeyEvent.KEYCODE_DPAD_RIGHT) {
      choose(
          Math.max(
              0,
              Math.min(
                  count() - 1,
                  index + (keyCode == android.view.KeyEvent.KEYCODE_DPAD_RIGHT ? 1 : -1))));
      return true;
    }
    return super.onKeyDown(keyCode, event);
  }

  private final class Ticks extends RecyclerView.Adapter<TickHolder> {
    @Override
    public int getItemCount() {
      return count();
    }

    @Override
    public @NonNull TickHolder onCreateViewHolder(@NonNull ViewGroup parent, int type) {
      return new TickHolder(new Tick(getContext()));
    }

    @Override
    public void onBindViewHolder(@NonNull TickHolder holder, int position) {
      Tick tick = (Tick) holder.itemView;
      tick.position = position;
      tick.invalidate();
      tick.setOnClickListener(v -> choose(position));
    }
  }

  private static final class TickHolder extends RecyclerView.ViewHolder {
    TickHolder(View view) {
      super(view);
    }
  }

  private final class Tick extends View {
    int position;
    final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);

    Tick(Context c) {
      super(c);
      setLayoutParams(new RecyclerView.LayoutParams(NativeTheme.dp(c, 14), -1));
      p.setTypeface(NativeTheme.font(c, "Cousine", false));
      p.setTextAlign(Paint.Align.CENTER);
      p.setTextSize(NativeTheme.dp(c, 11));
    }

    @Override
    protected void onDraw(Canvas canvas) {
      float scale = getResources().getDisplayMetrics().density;
      boolean major = position % 10 == 0;
      float height = major ? 22 : position % 5 == 0 ? 15 : 10;
      p.setColor(major ? NativeTheme.INK : NativeTheme.MUTED);
      p.setStrokeWidth(scale);
      canvas.drawLine(
          getWidth() / 2f,
          (15 - height / 2) * scale,
          getWidth() / 2f,
          (15 + height / 2) * scale,
          p);
    }
  }
}
