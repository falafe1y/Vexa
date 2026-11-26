package com.vexa.mobile;

import android.content.Context;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.TextView;
import androidx.annotation.NonNull;
import androidx.recyclerview.widget.DiffUtil;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.ListAdapter;
import androidx.recyclerview.widget.RecyclerView;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONObject;

final class NativeList extends RecyclerView {
  static final int HISTORY = 0,
      DAY = 1,
      ACCOUNT = 2,
      CATEGORY = 3,
      CHIP = 4,
      CHOICE = 5,
      LEGEND = 6,
      STATUS = 7;

  interface Action {
    void clicked(JSONObject data, View anchor);
  }

  static final class Row {
    final int kind;
    final String key, content;
    final JSONObject data;
    final boolean selected;

    Row(int kind, String key, JSONObject data, boolean selected) {
      this.kind = kind;
      this.key = kind + ":" + key;
      this.data = data;
      this.selected = selected;
      content = data.toString() + ":" + selected;
    }
  }

  final LinearLayoutManager manager;
  final Rows rows;
  Action action;
  Runnable nearEnd;
  boolean interactive = true;
  boolean compact;

  NativeList(Context c, boolean horizontal) {
    super(c);
    manager = new LinearLayoutManager(c, horizontal ? HORIZONTAL : VERTICAL, false);
    setLayoutManager(manager);
    rows = new Rows();
    setAdapter(rows);
    setItemAnimator(null);
    setOverScrollMode(OVER_SCROLL_NEVER);
    setClipToPadding(false);
    setHorizontalScrollBarEnabled(false);
    setVerticalScrollBarEnabled(false);
    addOnScrollListener(
        new OnScrollListener() {
          @Override
          public void onScrolled(@NonNull RecyclerView r, int dx, int dy) {
            checkEnd();
          }
        });
  }

  void checkEnd() {
    if (nearEnd != null
        && isShown()
        && manager.findLastVisibleItemPosition() >= rows.getItemCount() - 3) nearEnd.run();
  }

  void submit(List<Row> values) {
    rows.submitList(values, () -> post(this::checkEnd));
  }

  void refreshAmounts() {
    rows.notifyItemRangeChanged(0, rows.getItemCount(), "amountsHidden");
  }

  void enabled(boolean value) {
    interactive = value;
    for (int i = 0; i < getChildCount(); i++) {
      View child = getChildAt(i);
      ViewHolder h = getChildViewHolder(child);
      if (h instanceof Cell) ((Cell) h).enabled(value);
    }
  }

  static List<Row> items(JSONArray source, int kind) {
    List<Row> result = new ArrayList<>();
    for (int i = 0; i < source.length(); i++) {
      JSONObject d = source.optJSONObject(i);
      if (d != null) result.add(new Row(kind, d.optString("id", String.valueOf(i)), d, false));
    }
    return result;
  }

  final class Rows extends ListAdapter<Row, Cell> {
    private final Map<String, Long> ids = new HashMap<>();
    private long sequence;

    Rows() {
      super(
          new DiffUtil.ItemCallback<Row>() {
            @Override
            public boolean areItemsTheSame(@NonNull Row a, @NonNull Row b) {
              return a.key.equals(b.key);
            }

            @Override
            public boolean areContentsTheSame(@NonNull Row a, @NonNull Row b) {
              return a.content.equals(b.content);
            }
          });
      setHasStableIds(true);
    }

    @Override
    public long getItemId(int p) {
      String key = getItem(p).key;
      Long id = ids.get(key);
      if (id == null) {
        id = ++sequence;
        ids.put(key, id);
      }
      return id;
    }

    @Override
    public int getItemViewType(int p) {
      return getItem(p).kind;
    }

    @Override
    public @NonNull Cell onCreateViewHolder(@NonNull ViewGroup parent, int kind) {
      return new Cell(getContext(), kind);
    }

    @Override
    public void onBindViewHolder(@NonNull Cell cell, int p) {
      cell.bind(getItem(p));
    }

    @Override
    public void onViewRecycled(@NonNull Cell cell) {
      cell.itemView.setPressed(false);
      cell.itemView.cancelLongPress();
    }
  }

  final class Cell extends ViewHolder {
    final int kind;
    final LinearLayout box;
    final TextView[] t = new TextView[7];
    View icon;
    Row row;
    int chipType = Integer.MIN_VALUE;

    Cell(Context c, int kind) {
      super(new RowBox(c, kind));
      this.kind = kind;
      box = (LinearLayout) itemView;
      boolean chip = kind == CHIP;
      if (!chip) box.setGravity(Gravity.CENTER_VERTICAL);
      RecyclerView.LayoutParams cellParams =
          new RecyclerView.LayoutParams(chip ? NativeTheme.dp(c, 163) : -1, -2);
      if (chip) cellParams.rightMargin = NativeTheme.dp(c, 11);
      box.setLayoutParams(cellParams);
      box.setPadding(
          0,
          NativeTheme.dp(c, kind == DAY ? 18 : kind == CHOICE ? 0 : kind == ACCOUNT ? 22 : 15),
          0,
          NativeTheme.dp(c, kind == DAY ? 5 : kind == CHOICE ? 0 : kind == ACCOUNT ? 22 : 15));
      if (kind == HISTORY) {
        LinearLayout h = NativeTheme.row(c);
        NativeTheme.add(box, h, -2);
        icon = categoryIcon(c, "");
        h.addView(icon, NativeTheme.lp(NativeTheme.dp(c, 35), NativeTheme.dp(c, 35)));
        LinearLayout main = NativeTheme.column(c);
        LinearLayout.LayoutParams ml = new LinearLayout.LayoutParams(0, -2, 1);
        ml.leftMargin = NativeTheme.dp(c, 11);
        h.addView(main, ml);
        t[0] = text(c, 15, "Arimo", NativeTheme.INK);
        NativeTheme.single(t[0]);
        NativeTheme.add(main, t[0], -2);
        t[1] = text(c, 12, "Arimo", NativeTheme.MUTED);
        NativeTheme.single(t[1]);
        NativeTheme.gap(main, 5);
        NativeTheme.add(main, t[1], -2);
        LinearLayout amounts = NativeTheme.column(c);
        h.addView(amounts, new LinearLayout.LayoutParams(0, -2, .9f));
        for (int i = 2; i < 6; i++) {
          t[i] = text(c, i == 2 ? 13 : i == 4 ? 12 : 11, "Cousine", NativeTheme.INK);
          t[i].setGravity(Gravity.RIGHT);
          androidx.core.widget.TextViewCompat.setAutoSizeTextTypeUniformWithConfiguration(
              t[i],
              10,
              i == 2 ? 13 : i == 4 ? 12 : 11,
              1,
              android.util.TypedValue.COMPLEX_UNIT_DIP);
          NativeTheme.single(t[i]);
          LinearLayout.LayoutParams amountParams = NativeTheme.lp(-1, -2);
          if (i > 2) amountParams.topMargin = NativeTheme.dp(c, 5);
          amounts.addView(t[i], amountParams);
        }
        box.setMinimumHeight(NativeTheme.dp(c, 70));
      } else if (kind == DAY) {
        LinearLayout h = NativeTheme.row(c);
        NativeTheme.add(box, h, 38);
        t[0] = text(c, 30, "PTSerif", NativeTheme.INK);
        h.addView(t[0], NativeTheme.lp(-2, -1));
        t[1] = text(c, 12, "Arimo", NativeTheme.MUTED);
        LinearLayout.LayoutParams ml = new LinearLayout.LayoutParams(0, -1, 1);
        ml.leftMargin = NativeTheme.dp(c, 7);
        h.addView(t[1], ml);
        t[2] = text(c, 12, "Cousine", NativeTheme.MUTED);
        t[2].setGravity(Gravity.RIGHT | Gravity.CENTER_VERTICAL);
        h.addView(t[2], NativeTheme.lp(-2, -1));
        box.setFocusable(false);
        box.setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_YES);
        ViewCompatHeading.set(box);
      } else if (kind == ACCOUNT) {
        LinearLayout h = NativeTheme.row(c);
        NativeTheme.add(box, h, -2);
        LinearLayout left = NativeTheme.column(c), right = NativeTheme.column(c);
        h.addView(left, new LinearLayout.LayoutParams(0, -2, 1.25f));
        h.addView(right, new LinearLayout.LayoutParams(0, -2, 1));
        t[0] = text(c, 17, "Arimo", NativeTheme.INK);
        NativeTheme.bold(t[0], "Arimo");
        NativeTheme.single(t[0]);
        NativeTheme.add(left, t[0], -2);
        t[1] = text(c, 13, "Arimo", NativeTheme.MUTED);
        NativeTheme.add(left, t[1], -2);
        t[2] = text(c, 25, "PTSerif", NativeTheme.INK);
        NativeTheme.single(t[2]);
        t[2].setGravity(Gravity.RIGHT);
        NativeTheme.add(right, t[2], -2);
        androidx.core.widget.TextViewCompat.setAutoSizeTextTypeUniformWithConfiguration(
            t[2], 13, 25, 1, android.util.TypedValue.COMPLEX_UNIT_DIP);
        t[3] = text(c, 11, "Cousine", NativeTheme.MUTED);
        t[3].setGravity(Gravity.RIGHT);
        NativeTheme.add(right, t[3], -2);
        t[4] = text(c, 12, "Arimo", NativeTheme.MUTED);
        NativeTheme.add(box, t[4], -2);
        t[5] = text(c, 12, "Arimo", NativeTheme.EXPENSE);
        NativeTheme.add(box, t[5], -2);

        TextView more = text(c, 16, "Arimo", NativeTheme.MUTED);
        more.setText("⋯");
        more.setGravity(Gravity.TOP | Gravity.RIGHT);
        more.setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
        h.addView(more, NativeTheme.lp(NativeTheme.dp(c, 22), NativeTheme.dp(c, 28)));
      } else if (kind == CATEGORY) {
        LinearLayout h = NativeTheme.row(c);
        NativeTheme.add(box, h, -2);
        icon = categoryIcon(c, "");
        h.addView(icon, NativeTheme.lp(NativeTheme.dp(c, 31), NativeTheme.dp(c, 34)));
        t[0] = text(c, 14, "Arimo", NativeTheme.INK);
        NativeTheme.single(t[0]);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, -2, 1);
        lp.leftMargin = NativeTheme.dp(c, 9);
        h.addView(t[0], lp);

        box.setMinimumHeight(NativeTheme.dp(c, 70));
      } else if (kind == CHIP) {
        t[0] = text(c, compact ? 13 : 14, "Arimo", NativeTheme.INK);
        NativeTheme.single(t[0]);
        t[1] = text(c, compact ? 22 : 24, "PTSerif", NativeTheme.INK);
        NativeTheme.single(t[1]);
        t[2] = text(c, compact ? 11 : 12, "Arimo", NativeTheme.MUTED);
        NativeTheme.single(t[2]);
        NativeTheme.add(box, t[0], -2);
        NativeTheme.gap(box, compact ? 10 : 12);
        NativeTheme.add(box, t[1], -2);
        NativeTheme.gap(box, 5);
        NativeTheme.add(box, t[2], -2);
        int horizontal = NativeTheme.dp(c, 15), vertical = NativeTheme.dp(c, compact ? 12 : 15);
        box.setPadding(horizontal, vertical, horizontal, vertical);
        box.setMinimumHeight(NativeTheme.dp(c, compact ? 101 : 119));
        NativeTheme.shadow(box, 3);
      } else if (kind == CHOICE) {
        t[0] = text(c, 16, "Arimo", NativeTheme.INK);
        NativeTheme.single(t[0]);
        t[0].setPadding(NativeTheme.dp(c, 14), 0, NativeTheme.dp(c, 14), 0);
        NativeTheme.add(box, t[0], 52);
      } else if (kind == LEGEND) {
        LinearLayout h = NativeTheme.row(c);
        NativeTheme.add(box, h, -2);
        icon = new View(c);
        h.addView(icon, NativeTheme.lp(NativeTheme.dp(c, 10), NativeTheme.dp(c, 10)));
        t[0] = text(c, 14, "Arimo", NativeTheme.INK);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, -2, 1);
        lp.leftMargin = NativeTheme.dp(c, 8);
        h.addView(t[0], lp);
        t[1] = text(c, 12, "Cousine", NativeTheme.INK);
        h.addView(t[1], NativeTheme.lp(-2, -2));
        t[2] = text(c, 12, "Cousine", NativeTheme.MUTED);
        t[2].setGravity(Gravity.RIGHT);
        h.addView(t[2], NativeTheme.lp(NativeTheme.dp(c, 48), -2));
        box.setPadding(0, NativeTheme.dp(c, 9), 0, NativeTheme.dp(c, 10));
      } else {
        t[0] = text(c, 14, "Arimo", NativeTheme.MUTED);
        NativeTheme.add(box, t[0], -2);
      }
      box.setOnClickListener(
          v -> {
            if (row != null && interactive && action != null) action.clicked(row.data, box);
          });
      box.setOnLongClickListener(
          v -> {
            if (box.isClickable()) {
              box.performClick();
              return true;
            }
            return false;
          });
    }

    private TextView text(Context c, int size, String family, int color) {
      return NativeTheme.text(c, "", size, family, color);
    }

    void bind(Row value) {
      row = value;
      box.setPressed(false);
      box.cancelLongPress();
      JSONObject d = value.data;
      if (kind == HISTORY) {
        set(0, d.optString("historyTitle"));
        set(1, d.optString("historySubtitle"));
        ((TextView) icon).setText(d.optInt("type") == 2 ? "⇄" : d.optString("iconText"));
        int color =
            d.optInt("type") == 0
                ? NativeTheme.GREEN
                : d.optInt("type") == 1 ? NativeTheme.EXPENSE : NativeTheme.BLUE;
        String[] keys = {
          "historyAmountText",
          "historyValuationText",
          "historySecondaryAmountText",
          "historySecondaryValuationText"
        };
        for (int i = 0; i < 4; i++) {
          set(i + 2, NativeApp.amountText(d.optString(keys[i])));
          t[i + 2].setTextColor(i % 2 == 0 ? color : NativeTheme.MUTED);
        }
        box.setContentDescription(
            d.optString("dateText")
                + ", "
                + d.optString("accountText")
                + ", "
                + d.optString("historyTitle")
                + ", "
                + NativeApp.amountText(d.optString("primaryAmountText"))
                + ", "
                + d.optString("descriptionText"));
      } else if (kind == DAY) {
        set(0, d.optString("dayText"));
        set(1, d.optString("monthText"));
        set(2, NativeApp.amountText(d.optString("totalText")));
        t[2].setTextColor(
            d.optBoolean("negative")
                ? NativeTheme.EXPENSE
                : d.optBoolean("positive") ? NativeTheme.GREEN : NativeTheme.MUTED);
      } else if (kind == ACCOUNT) {
        set(0, d.optString("name"));
        set(1, d.optString("typeText") + " · " + d.optString("currencyCode"));
        set(2, NativeApp.amountText(d.optString("primaryText")));
        boolean credit = d.optBoolean("isCreditCard");
        set(3, credit ? d.optString("primaryLabel") : "");
        set(4, credit ? "Лимит: " + NativeApp.amountText(d.optString("creditLimitText")) : "");
        set(5, credit ? "Долг: " + NativeApp.amountText(d.optString("debtText")) : "");
      } else if (kind == CATEGORY) {
        set(0, d.optString("name"));
        ((TextView) icon).setText(d.optString("initial"));
      } else if (kind == CHIP) {
        set(0, d.optString("name"));
        int type = d.optInt("type");
        if (chipType != type) {
          chipType = type;
          String path = type == 3
              ? "M4 10l8-6 8 6 M3 20h18 M6 11v6 M12 11v6 M18 11v6"
              : type == 0
                  ? "M3 6h18v13H3z M14 12a2 2 0 1 1-4 0a2 2 0 1 1 4 0"
                  : "M3 6h18v13H3z M3 10h18 M6 15h5";
          t[0].setCompoundDrawables(null, null,
              NativeTheme.iconDrawable(box.getContext(), path, NativeTheme.MUTED, 17), null);
          t[0].setCompoundDrawablePadding(NativeTheme.dp(box.getContext(), 4));
        }
        set(1, NativeApp.amountText(d.optString("primaryText")));
        set(
            2,
            d.optBoolean("isCreditCard")
                ? "Долг " + NativeApp.amountText(d.optString("debtText"))
                : d.optString("typeText"));
        t[2].setTextColor(d.optBoolean("isCreditCard") ? NativeTheme.EXPENSE : NativeTheme.MUTED);
        float balance = t[1].getPaint().measureText(t[1].getText().toString());
        float detail = t[2].getPaint().measureText(t[2].getText().toString());
        box.getLayoutParams().width = Math.max(
            NativeTheme.dp(box.getContext(), 163), Math.min(
                NativeTheme.dp(box.getContext(), 220),
                Math.round(Math.max(balance, detail)) + NativeTheme.dp(box.getContext(), 30)));
      } else if (kind == CHOICE) {
        set(0, d.optString("name"));
        int choiceColor = d.optBoolean("danger") ? NativeTheme.ACCENT : NativeTheme.INK;
        t[0].setTextColor(choiceColor);
        String path = d.optString("iconPath");
        t[0].setCompoundDrawablePadding(NativeTheme.dp(box.getContext(), 12));
        t[0].setCompoundDrawables(path.isEmpty() ? null
            : NativeTheme.iconDrawable(box.getContext(), path, choiceColor, 20), null, null, null);
        t[0].setTypeface(NativeTheme.font(box.getContext(), "Arimo", value.selected));
      } else if (kind == LEGEND) {
        set(0, d.optString("name"));
        set(1, NativeApp.amountText(d.optString("amountText")));
        set(2, d.optString("shareText"));
        icon.setBackground(NativeTheme.rounded(
            box.getContext(), d.optInt("color", NativeTheme.MUTED), 0, 3));
      } else set(0, d.optString("text"));
      box.setSelected(value.selected);
      if (kind == CHIP) {
        box.setBackground(NativeTheme.roundedBackground(box.getContext(),
            value.selected ? NativeTheme.SIDEBAR : 0x80f9f6ea, NativeTheme.SOFT,
            value.selected ? 0x66b84932 : 0x55bbb5a8, 17));
      } else {
        box.setBackground(NativeTheme.roundedBackground(box.getContext(),
            kind == CHOICE && value.selected ? NativeTheme.SOFT : 0,
            NativeTheme.SIDEBAR, 0, kind == CHOICE ? 16 : 0));
      }
      enabled(interactive);
    }

    void enabled(boolean value) {
      boolean click =
          kind != DAY
              && kind != LEGEND
              && kind != STATUS
              && !(kind == HISTORY && row != null && row.data.optBoolean("automaticInterest"));
      box.setEnabled(value);
      box.setClickable(click && value);
      box.setLongClickable(click && value);
      box.setFocusable(click);
    }

    void set(int i, String value) {
      t[i].setText(value);
      t[i].setVisibility(value.isEmpty() ? GONE : VISIBLE);
    }
  }

  private static final class RowBox extends LinearLayout {
    private final int kind;
    private final android.graphics.Paint paint = new android.graphics.Paint();

    RowBox(Context c, int kind) {
      super(c);
      this.kind = kind;
      setOrientation(VERTICAL);
    }

    @Override
    protected void dispatchDraw(android.graphics.Canvas canvas) {
      super.dispatchDraw(canvas);
      if (kind == ACCOUNT || kind == CATEGORY || kind == LEGEND || kind == HISTORY || kind == DAY) {
        paint.setColor(kind == DAY ? NativeTheme.LINE : 0x77bbb5a8);
        canvas.drawRect(
            0, getHeight() - NativeTheme.dp(getContext(), 1), getWidth(), getHeight(), paint);
      }
    }
  }

  private static TextView categoryIcon(Context c, String value) {
    TextView t = NativeTheme.text(c, value, 19, "PTSerif", NativeTheme.INK);
    t.setGravity(Gravity.CENTER);
    t.setBackground(NativeTheme.rounded(c, 0x66f9f6ea, 0x66bbb5a8, 11));
    t.setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
    return t;
  }

  private static final class ViewCompatHeading {
    static void set(View v) {
      androidx.core.view.ViewCompat.setAccessibilityHeading(v, true);
    }
  }
}
