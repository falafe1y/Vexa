package com.vexa.mobile;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.text.TextUtils;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.HashMap;
import java.util.Map;

final class NativeTheme {
  static final int PAPER = 0xfff3eddf,
      SIDEBAR = 0xfff9f6ea,
      SOFT = 0xffe9e0ce,
      INK = 0xff031528,
      MUTED = 0xff59616a,
      LINE = 0xffbbb5a8,
      ACCENT = 0xffb84932,
      INCOME = 0xff2e5947,
      EXPENSE = 0xffa92424,
      GREEN = 0xff176c33,
      BLUE = 0xff285f9e;
  static final int[] SECTORS = {
    0xffd67b50, 0xffe3895a, 0xffeb9766, 0xfff0a675, 0xfff5b487, 0xfff8c29b, 0xfffbd0ae
  };
  private static final Map<String, Typeface> FONTS = new HashMap<>();
  private static final Map<TextView, String> STYLES = new java.util.WeakHashMap<>();

  private NativeTheme() {}

  static int dp(Context c, float value) {
    return Math.round(value * c.getResources().getDisplayMetrics().density);
  }

  static Typeface font(Context c, String name, boolean bold) {
    String file = name + "-" + (bold ? "700" : "400") + "-normal.ttf";
    Typeface result = FONTS.get(file);
    if (result == null) {
      result = Typeface.createFromAsset(c.getAssets(), "vexa/fonts/" + file);
      FONTS.put(file, result);
    }
    return result;
  }

  static TextView text(Context c, String value, float size, String family, int color) {
    TextView t = new EditorialText(c);
    t.setText(value);
    t.setTextSize(TypedValue.COMPLEX_UNIT_DIP, size);
    t.setTypeface(font(c, family, false));
    t.setTextColor(color);
    t.setIncludeFontPadding(false);
    t.setGravity(Gravity.CENTER_VERTICAL);
    return t;
  }

  static TextView text(Context c, String value, float size) {
    return text(c, value, size, "Arimo", INK);
  }

  static void bold(TextView t, String family) {
    t.setTypeface(font(t.getContext(), family, true));
  }

  static GradientDrawable box(int fill, int stroke, Context c) {
    GradientDrawable d = new GradientDrawable();
    d.setColor(fill);
    if (stroke != 0) d.setStroke(dp(c, 1), stroke);
    return d;
  }

  static StateListDrawable background(Context c, int normal, int pressed, int border) {
    StateListDrawable d = new StateListDrawable();
    d.addState(new int[] {android.R.attr.state_pressed}, box(pressed, border, c));
    d.addState(new int[] {}, box(normal, border, c));
    return d;
  }

  static TextView button(Context c, String value, Runnable action) {
    TextView t = text(c, value, 14);
    t.setGravity(Gravity.CENTER);
    t.setMinHeight(dp(c, 44));
    t.setPadding(dp(c, 8), 0, dp(c, 8), 0);
    t.setBackground(background(c, 0, SOFT, 0));
    t.setFocusable(true);
    t.setClickable(true);
    t.setOnClickListener(v -> action.run());
    t.setAccessibilityDelegate(
        new View.AccessibilityDelegate() {
          @Override
          public void onInitializeAccessibilityNodeInfo(
              View host, android.view.accessibility.AccessibilityNodeInfo info) {
            super.onInitializeAccessibilityNodeInfo(host, info);
            info.setClassName("android.widget.Button");
          }
        });
    return t;
  }

  static void set(TextView t, CharSequence value) {
    if (!android.text.TextUtils.equals(t.getText(), value)) t.setText(value);
  }

  static void tab(TextView t) {
    ((EditorialText) t).underline = true;
  }

  private static final class EditorialText extends TextView {
    boolean underline;
    private final Paint p = new Paint();

    EditorialText(Context c) {
      super(c);
    }

    @Override
    protected void onDraw(Canvas canvas) {
      super.onDraw(canvas);
      if (underline && isSelected()) {
        p.setColor(ACCENT);
        canvas.drawRect(0, getHeight() - dp(getContext(), 2), getWidth(), getHeight(), p);
      }
    }
  }

  static void filled(TextView t, int color) {
    if (("fill" + color).equals(STYLES.get(t))) return;
    STYLES.put(t, "fill" + color);
    t.setTextColor(SIDEBAR);
    bold(t, "Arimo");
    t.setBackground(background(t.getContext(), color, INK, color));
  }

  static void outlined(TextView t, boolean selected, int color) {
    String style = "outline" + selected + ":" + color;
    if (style.equals(STYLES.get(t))) return;
    STYLES.put(t, style);
    t.setSelected(selected);
    t.setTextColor(selected ? SIDEBAR : INK);
    t.setBackground(background(t.getContext(), selected ? color : 0, SOFT, color));
  }

  static LinearLayout column(Context c) {
    LinearLayout l = new LinearLayout(c);
    l.setOrientation(LinearLayout.VERTICAL);
    return l;
  }

  static LinearLayout row(Context c) {
    LinearLayout l = new LinearLayout(c);
    l.setOrientation(LinearLayout.HORIZONTAL);
    l.setGravity(Gravity.CENTER_VERTICAL);
    return l;
  }

  static LinearLayout.LayoutParams lp(int width, int height) {
    return new LinearLayout.LayoutParams(width, height);
  }

  static void add(LinearLayout parent, View child, int height) {
    parent.addView(child, lp(-1, height < 0 ? height : dp(parent.getContext(), height)));
  }

  static void gap(LinearLayout parent, int height) {
    add(parent, new View(parent.getContext()), height);
  }

  static void line(LinearLayout parent, int color) {
    View v = new View(parent.getContext());
    v.setBackgroundColor(color);
    parent.addView(v, lp(-1, dp(parent.getContext(), 1)));
  }

  static void horizontalPadding(View v, int value) {
    int p = dp(v.getContext(), value);
    v.setPadding(p, v.getPaddingTop(), p, v.getPaddingBottom());
  }

  static void single(TextView t) {
    t.setSingleLine(true);
    t.setEllipsize(TextUtils.TruncateAt.END);
  }

  static EditText edit(
      Context c, String label, String initial, String hint, boolean numeric, int maxLength) {
    EditText e = new EditText(c);
    e.setTextSize(TypedValue.COMPLEX_UNIT_DIP, 16);
    e.setTypeface(font(c, "Arimo", false));
    e.setTextColor(INK);
    e.setHintTextColor(MUTED);
    e.setSelectAllOnFocus(false);
    e.setSingleLine(true);
    e.setPadding(0, 0, 0, 0);
    e.setMinHeight(dp(c, 44));
    e.setBackground(null);
    e.setInputType(
        numeric
            ? android.text.InputType.TYPE_CLASS_NUMBER
                | android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
            : android.text.InputType.TYPE_CLASS_TEXT
                | android.text.InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
    if (maxLength > 0)
      e.setFilters(
          new android.text.InputFilter[] {new android.text.InputFilter.LengthFilter(maxLength)});
    if (numeric)
      e.setKeyListener(android.text.method.DigitsKeyListener.getInstance("0123456789.,"));
    e.setText(initial);
    e.setHint(hint);
    e.setContentDescription(label);
    if (android.os.Build.VERSION.SDK_INT >= 29) {
      GradientDrawable cursor = box(ACCENT, 0, c);
      cursor.setSize(dp(c, 2), dp(c, 24));
      e.setTextCursorDrawable(cursor);
    }
    e.setHighlightColor(SOFT);
    return e;
  }

  static View underlined(Context c, View field) {
    android.widget.FrameLayout box = new android.widget.FrameLayout(c);
    box.addView(field, new android.widget.FrameLayout.LayoutParams(-1, dp(c, 44)));
    View line = new View(c);
    line.setBackgroundColor(INK);
    box.addView(line, new android.widget.FrameLayout.LayoutParams(-1, dp(c, 1), Gravity.BOTTOM));
    field.setOnFocusChangeListener(
        (view, focused) -> {
          line.setBackgroundColor(focused ? ACCENT : INK);
          line.getLayoutParams().height = dp(c, focused ? 2 : 1);
          line.requestLayout();
        });
    return box;
  }

  static android.graphics.drawable.Drawable iconDrawable(
      Context c, String data, int color, int size) {
    android.graphics.Path path = androidx.core.graphics.PathParser.createPathFromPathData(data);
    android.graphics.drawable.ShapeDrawable d =
        new android.graphics.drawable.ShapeDrawable(
            new android.graphics.drawable.shapes.PathShape(path, 24, 24));
    d.getPaint().setColor(color);
    d.getPaint().setStyle(Paint.Style.STROKE);
    d.getPaint().setStrokeWidth(1.5f);
    d.getPaint().setStrokeCap(Paint.Cap.ROUND);
    d.getPaint().setStrokeJoin(Paint.Join.ROUND);
    d.setIntrinsicWidth(dp(c, size));
    d.setIntrinsicHeight(dp(c, size));
    d.setBounds(0, 0, dp(c, size), dp(c, size));
    return d;
  }

  static final class Icon extends View {
    private final android.graphics.Path path;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private int color;

    Icon(Context c, String data, int value) {
      super(c);
      path = androidx.core.graphics.PathParser.createPathFromPathData(data);
      color = value;
      setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
    }

    void color(int value) {
      if (color != value) {
        color = value;
        invalidate();
      }
    }

    @Override
    protected void onDraw(Canvas canvas) {
      super.onDraw(canvas);
      canvas.save();
      float size = Math.min(getWidth(), getHeight());
      canvas.translate((getWidth() - size) / 2, (getHeight() - size) / 2);
      canvas.scale(size / 24, size / 24);
      paint.setColor(color);
      paint.setStyle(Paint.Style.STROKE);
      paint.setStrokeWidth(1.5f);
      paint.setStrokeCap(Paint.Cap.ROUND);
      paint.setStrokeJoin(Paint.Join.ROUND);
      canvas.drawPath(path, paint);
      canvas.restore();
    }
  }
}
