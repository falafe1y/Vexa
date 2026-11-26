package com.vexa.mobile;

import android.app.Activity;
import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.widget.FrameLayout;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsCompat;
import java.util.Iterator;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class NativeApp {
  private static final java.util.concurrent.ExecutorService DECODER =
      java.util.concurrent.Executors.newSingleThreadExecutor(
          runnable -> {
            Thread thread = new Thread(runnable, "VexaUiData");
            thread.setDaemon(true);
            return thread;
          });
  private static final Handler MAIN = new Handler(Looper.getMainLooper());
  private static NativeApp current;
  private static final JSONObject STATE = new JSONObject();
  private static boolean started;
  private static boolean amountsHidden;
  private static long sequence;
  final Activity activity;
  final FrameLayout root;
  final NativeScreens screens;
  final NativeForms forms;

  @SuppressWarnings("deprecation")
  private NativeApp(Activity activity) {
    this.activity = activity;
    if (activity.getActionBar() != null) activity.getActionBar().hide();
    activity
        .getWindow()
        .setSoftInputMode(android.view.WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
    WindowCompat.setDecorFitsSystemWindows(activity.getWindow(), false);
    root = new FrameLayout(activity);
    root.setBackgroundColor(NativeTheme.PAPER);
    root.setFocusableInTouchMode(true);
    screens = new NativeScreens(this);
    root.addView(screens.shell, new FrameLayout.LayoutParams(-1, -1));
    forms = new NativeForms(this);
    ViewCompat.setOnApplyWindowInsetsListener(
        root,
        (v, insets) -> {
          androidx.core.graphics.Insets bars =
              insets.getInsets(
                  WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.displayCutout());
          androidx.core.graphics.Insets ime = insets.getInsets(WindowInsetsCompat.Type.ime());
          v.setPadding(bars.left, bars.top, bars.right, Math.max(bars.bottom, ime.bottom));
          return insets;
        });
    activity.addContentView(root, new android.view.ViewGroup.LayoutParams(-1, -1));
    ViewCompat.requestApplyInsets(root);
    androidx.core.view.WindowInsetsControllerCompat controller =
        WindowCompat.getInsetsController(activity.getWindow(), root);
    controller.setAppearanceLightStatusBars(true);
    controller.setAppearanceLightNavigationBars(true);
    screens.update(STATE);
    root.requestFocus();
  }

  public static void start(Context context) {
    if (!(context instanceof Activity)) throw new IllegalArgumentException("Activity required");
    MAIN.post(
        () -> {
          started = true;
          reconnect((Activity) context);
          send("snapshot");
        });
  }

  static void reconnect(Activity activity) {
    if (!started) return;
    if (current != null && current.activity == activity) return;
    if (current != null) detach(current.activity);
    current = new NativeApp(activity);
  }

  static void detach(Activity activity) {
    if (current != null && current.activity == activity) {
      current.forms.closeAll();
      if (current.root.getParent() instanceof android.view.ViewGroup)
        ((android.view.ViewGroup) current.root.getParent()).removeView(current.root);
      current = null;
    }
  }

  static boolean active(Activity activity) {
    return current != null && current.activity == activity;
  }

  static boolean back() {
    if (current == null) return false;
    if (current.forms.back()) return true;
    if (current.screens.page() != 0) {
      current.screens.show(0);
      send("resetHistory");
      return true;
    }
    return false;
  }

  public static void update(String input) {
    DECODER.execute(
        () -> {
          JSONObject message = parse(input);
          MAIN.post(() -> apply(message));
        });
  }

  private static void apply(JSONObject message) {
    JSONObject changes = message.optJSONObject("state");
    JSONObject append = message.optJSONObject("historyAppend");
    if (append != null) {
      JSONArray existing = array("historyModel");
      if (existing.length() != append.optInt("count")
          || STATE.optLong("historyRevision") != append.optLong("revision")) {
        send("snapshot");
        return;
      }
      JSONArray joined = new JSONArray();
      for (int i = 0; i < existing.length(); i++) joined.put(existing.opt(i));
      JSONArray added = append.optJSONArray("items");
      if (added != null) for (int i = 0; i < added.length(); i++) joined.put(added.opt(i));
      if (changes == null) changes = new JSONObject();
      put(changes, "historyModel", joined);
    }
    if (changes != null) {
      Iterator<String> keys = changes.keys();
      while (keys.hasNext()) {
        String key = keys.next();
        put(STATE, key, changes.opt(key));
      }
      if (current != null) {
        current.screens.update(changes);
        current.forms.update();
      }
    }
    JSONObject result = message.optJSONObject("result");
    if (result != null && current != null) current.forms.result(result);
  }

  static boolean amountsHidden() {
    return amountsHidden;
  }

  static String amountText(String value) {
    return amountsHidden && !value.isEmpty() ? "******" : value;
  }

  static void toggleAmounts() {
    amountsHidden = !amountsHidden;
    if (current != null)
      current.screens.update(data("amountsHidden", amountsHidden));
  }

  static JSONObject state() {
    return STATE;
  }

  static String string(String key) {
    return STATE.optString(key, "");
  }

  static boolean flag(String key) {
    return STATE.optBoolean(key, false);
  }

  static JSONArray array(String key) {
    JSONArray a = STATE.optJSONArray(key);
    return a == null ? new JSONArray() : a;
  }

  static JSONObject object(String key) {
    JSONObject o = STATE.optJSONObject(key);
    return o == null ? new JSONObject() : o;
  }

  static JSONObject parse(String json) {
    try {
      return new JSONObject(json);
    } catch (JSONException error) {
      throw new IllegalArgumentException(error);
    }
  }

  static void put(JSONObject target, String key, Object value) {
    try {
      target.put(key, value);
    } catch (JSONException error) {
      throw new IllegalArgumentException(error);
    }
  }

  static JSONObject data(Object... pairs) {
    JSONObject o = new JSONObject();
    for (int i = 0; i < pairs.length; i += 2) put(o, (String) pairs[i], pairs[i + 1]);
    return o;
  }

  static void send(String name, Object... pairs) {
    JSONObject data = data(pairs);
    put(data, "command", name);
    command(data.toString());
  }

  static long submit(String name, JSONObject data) {
    long id = ++sequence;
    put(data, "command", name);
    put(data, "request", id);
    command(data.toString());
    return id;
  }

  private static native void command(String data);
}
