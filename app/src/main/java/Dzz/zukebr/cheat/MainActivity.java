package Dzz.zukebr.cheat;

import android.app.Activity;
import android.content.Context;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.WindowManager;

public class MainActivity extends Activity {

    private static final String NATIVE_TAG = "ZUKEBR-STARTUP";
    private static final String nativeLoadError;
    static {
        String error = null;
        try {
            System.loadLibrary("DMZCore");
            System.loadLibrary("ZukeBr");
            android.util.Log.i(NATIVE_TAG, "Loaded DMZCore and ZukeBr");
        } catch (UnsatisfiedLinkError e) {
            error = android.util.Log.getStackTraceString(e);
            android.util.Log.e(NATIVE_TAG, "Cannot load native libraries", e);
        } catch (SecurityException e) {
            error = android.util.Log.getStackTraceString(e);
            android.util.Log.e(NATIVE_TAG, "Native library loading denied", e);
        }
        nativeLoadError = error;
    }

    public static WindowManager manager;
    public static WindowManager.LayoutParams vParams;
    public static View vTouch;
    public static GLES3JNIView display;

    // Input window shared by the standalone Activity and the injected menu.
    // Stable pointer IDs survive index changes when one finger is lifted.
    private static final class MenuTouchView extends View {
        private int primaryId = -1, scrollId = -1;
        private boolean touching = false, mouseDown = false;
        private final float touchSlop;

        MenuTouchView(Context context) {
            super(context);
            touchSlop = ViewConfiguration.get(context).getScaledTouchSlop();
        }

        private float screenX(MotionEvent e, int index) {
            return e.getX(index) + e.getRawX() - e.getX(0);
        }
        private float screenY(MotionEvent e, int index) {
            return e.getY(index) + e.getRawY() - e.getY(0);
        }
        private void touch(MotionEvent e, int action, int count, int index) {
            GLES3JNIView.MotionEventTouch(action, count, screenX(e, index), screenY(e, index), touchSlop);
        }
        private void cancelInput() {
            GLES3JNIView.MotionEventTouch(MotionEvent.ACTION_CANCEL, 0, 0, 0, touchSlop);
            touching = mouseDown = false;
            primaryId = scrollId = -1;
        }
        private int remainingPointer(MotionEvent e, int exclude, int other) {
            for (int i = 0; i < e.getPointerCount(); ++i)
                if (i != exclude && e.getPointerId(i) != other) return i;
            return -1;
        }
        private int updatePointers(MotionEvent e, int exclude) {
            int primary = e.findPointerIndex(primaryId);
            if (primary < 0 || primary == exclude) {
                primary = remainingPointer(e, exclude, -1);
                primaryId = primary >= 0 ? e.getPointerId(primary) : -1;
            }
            int count = e.getPointerCount() - (exclude >= 0 ? 1 : 0);
            if (count < 2) { scrollId = -1; return primary; }
            int scroll = e.findPointerIndex(scrollId);
            if (scroll < 0 || scroll == exclude || scroll == primary) {
                scroll = remainingPointer(e, exclude, primaryId);
                scrollId = scroll >= 0 ? e.getPointerId(scroll) : -1;
            }
            return scroll;
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            final int action = e.getActionMasked();
            final int tool = e.getToolType(0);
            if (tool == MotionEvent.TOOL_TYPE_MOUSE || tool == MotionEvent.TOOL_TYPE_STYLUS
                    || tool == MotionEvent.TOOL_TYPE_ERASER) {
                if (touching) cancelInput();
                final float x = screenX(e, 0), y = screenY(e, 0);
                if (action == MotionEvent.ACTION_DOWN) {
                    mouseDown = e.getButtonState() == 0
                            || (e.getButtonState() & MotionEvent.BUTTON_PRIMARY) != 0;
                    if (mouseDown) GLES3JNIView.MotionEventClick(true, x, y);
                } else if (action == MotionEvent.ACTION_UP) {
                    GLES3JNIView.MotionEventClick(false, x, y);
                    mouseDown = false;
                } else if (action == MotionEvent.ACTION_MOVE) {
                    GLES3JNIView.MotionEventPos(x, y);
                } else if (action == MotionEvent.ACTION_CANCEL) cancelInput();
                return true;
            }
            if (action == MotionEvent.ACTION_DOWN) {
                if (mouseDown || touching) cancelInput();
                touching = true;
                primaryId = e.getPointerId(0);
                scrollId = -1;
                touch(e, action, 1, 0);
            } else if (touching && action == MotionEvent.ACTION_MOVE) {
                int index = updatePointers(e, -1);
                if (index >= 0) touch(e, action, e.getPointerCount(), index);
                else cancelInput();
            } else if (touching && (action == MotionEvent.ACTION_POINTER_DOWN
                    || action == MotionEvent.ACTION_POINTER_UP)) {
                int exclude = action == MotionEvent.ACTION_POINTER_UP ? e.getActionIndex() : -1;
                int index = updatePointers(e, exclude);
                int count = e.getPointerCount() - (exclude >= 0 ? 1 : 0);
                if (index >= 0) touch(e, action, count, index);
                else cancelInput();
            } else if (touching && action == MotionEvent.ACTION_UP) {
                touch(e, action, 0, 0);
                touching = false;
                primaryId = scrollId = -1;
            } else if (action == MotionEvent.ACTION_CANCEL) cancelInput();
            return true;
        }

        @Override public boolean onGenericMotionEvent(MotionEvent e) {
            final int action = e.getActionMasked();
            final float x = screenX(e, 0), y = screenY(e, 0);
            if (action == MotionEvent.ACTION_SCROLL) {
                GLES3JNIView.MotionEventWheel(x, y,
                        e.getAxisValue(MotionEvent.AXIS_HSCROLL), e.getAxisValue(MotionEvent.AXIS_VSCROLL));
                return true;
            }
            if (action == MotionEvent.ACTION_HOVER_MOVE || action == MotionEvent.ACTION_HOVER_ENTER) {
                GLES3JNIView.MotionEventPos(x, y);
                return true;
            }
            if (action == MotionEvent.ACTION_BUTTON_PRESS || action == MotionEvent.ACTION_BUTTON_RELEASE) {
                boolean down = (e.getButtonState() & MotionEvent.BUTTON_PRIMARY) != 0;
                // Android can report DOWN and BUTTON_PRESS for the same press.
                if (down != mouseDown) {
                    mouseDown = down;
                    GLES3JNIView.MotionEventClick(down, x, y);
                } else GLES3JNIView.MotionEventPos(x, y);
                return true;
            }
            return super.onGenericMotionEvent(e);
        }

        @Override public void onWindowFocusChanged(boolean hasWindowFocus) {
            super.onWindowFocusChanged(hasWindowFocus);
            if (!hasWindowFocus) cancelInput();
        }
        @Override protected void onDetachedFromWindow() {
            cancelInput();
            super.onDetachedFromWindow();
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // Verifica permissão (opcional, mas bom ter se rodar como app)
        // if (!android.provider.Settings.canDrawOverlays(this)) { ... }

        final Activity activity = this;
        getWindow().getDecorView().post(new Runnable() {
            @Override public void run() {
                if (!activity.isFinishing()) Start(activity);
            }
        });
    }

    private static void showStartupError(final Activity activity, final String detail) {
        activity.runOnUiThread(new Runnable() {
            @Override public void run() {
                if (activity.isFinishing()) return;
                new android.app.AlertDialog.Builder(activity)
                    .setTitle("ZUKE BR - Erreur de demarrage")
                    .setMessage(detail)
                    .setPositiveButton("Fermer", null)
                    .show();
            }
        });
    }

    public static void Start(Context context) {
        if (!(context instanceof Activity))
            throw new IllegalArgumentException("Dzz.zukebr.cheat.MainActivity.Start requires an Activity");
        final Activity activity = (Activity) context;
        if (nativeLoadError != null) {
            showStartupError(activity, "Chargement de libDMZCore.so / libZukeBr.so\n\n" + nativeLoadError);
            return;
        }
        if (display != null && display.getParent() != null) return;
        manager = activity.getWindowManager();

        // 1. Configura a View de TOQUE (Hitbox) usa isWindow=false
        vParams = getAttributes(false);

        // 2. Configura a View de DESENHO (ImGui) usa isWindow=true
        WindowManager.LayoutParams wParams = getAttributes(true);

        // Cria as views
        display = new GLES3JNIView(context);
        vTouch = new MenuTouchView(context);

        // Adiciona na tela
        manager.addView(vTouch, vParams);
        manager.addView(display, wParams);

        // MenuTouchView routes finger gestures, mouse hover and both wheel axes.

        // Loop de atualização da Hitbox
        final Handler handler = new Handler();
        handler.postDelayed(new Runnable() {
            @Override
            public void run() {
                try {
                    String rectString = GLES3JNIView.getWindowRect();
                    // Proteção contra string nula ou vazia
                    if (rectString != null && !rectString.equals("0|0|0|0")) {
                        String[] rect = rectString.split("\\|");
                        vParams.x = Integer.parseInt(rect[0]);
                        vParams.y = Integer.parseInt(rect[1]);
                        vParams.width = Integer.parseInt(rect[2]);
                        vParams.height = Integer.parseInt(rect[3]);
                        manager.updateViewLayout(vTouch, vParams);
                    } else {
                        // Se o menu fechar, zera a hitbox
                        if(vParams.width != 0) {
                            vParams.width = 0;
                            vParams.height = 0;
                            manager.updateViewLayout(vTouch, vParams);
                        }
                    }
                } catch (Exception e) {
                    // Evita crash se o parse falhar
                }
                handler.postDelayed(this, 20);
            }
        }, 20);
    }

    // --- ESSE É O MÉTODO MÁGICO QUE VOCÊ MANDOU ---
    // Ele configura as flags perfeitamente para jogos
    public static WindowManager.LayoutParams getAttributes(boolean isWindow) {
        WindowManager.LayoutParams params = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.TYPE_APPLICATION, // Tipo padrão para Activity/Injection
                0, // Flags serão definidas abaixo
                PixelFormat.TRANSPARENT);

        // Flags para garantir que o overlay funcione em cima de jogos Fullscreen
        params.flags = WindowManager.LayoutParams.FLAG_FULLSCREEN
                | WindowManager.LayoutParams.FLAG_TRANSLUCENT_STATUS
                | WindowManager.LayoutParams.FLAG_TRANSLUCENT_NAVIGATION
                | WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                // Keep this non-focusable ImGui overlay BELOW Android IME.
                // Without ALT_FOCUSABLE_IM, non-focusable windows can cover the keyboard.
                | WindowManager.LayoutParams.FLAG_ALT_FOCUSABLE_IM
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN;
        // FLAG_LAYOUT_IN_OVERSCAN foi depreciado mas alguns mods antigos usam

        if (isWindow) {
            // Se for a janela de desenho (ImGui), o toque deve passar direto!
            params.flags |= WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                    | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE;

            // Formato RGBA 8888 garante a transparência do fundo
            params.format = PixelFormat.RGBA_8888;

            params.width = WindowManager.LayoutParams.MATCH_PARENT;
            params.height = WindowManager.LayoutParams.MATCH_PARENT;
        } else {
            // Se for a Hitbox (vTouch), ela começa tamanho 0
            params.width = 0;
            params.height = 0;
        }

        // Suporte para Notch (Recorte de câmera)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            params.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        }

        params.gravity = Gravity.LEFT | Gravity.TOP;
        params.x = 0;
        params.y = 0;

        return params;
    }
}
