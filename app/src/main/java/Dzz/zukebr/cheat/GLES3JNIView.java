package Dzz.zukebr.cheat;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.DialogInterface;
import android.graphics.PixelFormat;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.widget.TextView;
import android.opengl.GLSurfaceView;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.Button;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class GLES3JNIView extends GLSurfaceView implements GLSurfaceView.Renderer {

    // Contexte (Activity du jeu) pour le clavier natif.
    private static Context sContext;
    // Presse-papiers Android : cree ICI (thread UI) — getSystemService depuis le
    // thread GL (sans Looper) peut lever une exception sur certaines versions.
    private static ClipboardManager sClipboard;

    public GLES3JNIView(Context context) {
        super(context);
        sContext = context;
        try {
            sClipboard = (ClipboardManager) context.getSystemService(Context.CLIPBOARD_SERVICE);
        } catch (Throwable t) {
            sClipboard = null;
        }

        // 1. Configuração para suportar transparência (Alpha Channel)
        // R=8, G=8, B=8, A=8, Depth=16, Stencil=0
        setEGLConfigChooser(8, 8, 8, 8, 16, 0);

        // 2. Define o formato do holder como Translúcido
        // Isso é essencial para ver o jogo atrás do menu
        getHolder().setFormat(PixelFormat.TRANSLUCENT);

        // 3. Define a versão do OpenGL ES (3.0)
        setEGLContextClientVersion(3);

        // 4. Define quem vai desenhar (esta própria classe)
        setRenderer(this);
    }

    private volatile boolean nativeFailed = false;
    private volatile boolean nativeReady = false;

    private void nativeError(final String stage, final Throwable cause) {
        if (nativeFailed) return;
        nativeFailed = true;
        android.util.Log.e("ZUKEBR-STARTUP", "JNI " + stage + " failed", cause);
        final Context context = getContext();
        post(new Runnable() {
            @Override public void run() {
                if (context instanceof android.app.Activity) {
                    new android.app.AlertDialog.Builder(context)
                        .setTitle("ZUKE BR - JNI " + stage)
                        .setMessage(android.util.Log.getStackTraceString(cause))
                        .setPositiveButton("Fermer", null)
                        .show();
                }
            }
        });
    }

    // --- MÉTODOS DO RENDERER (Chamados pelo Android) ---

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        // Quando a tela é criada, iniciamos o ImGui no C++
        try {
            init();
            nativeReady = true;
        } catch (LinkageError e) {
            nativeError("init", e);
        } catch (RuntimeException e) {
            nativeError("init", e);
        }
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        // Quando a tela muda de tamanho (rotação), avisamos o C++
        if (!nativeReady || nativeFailed) return;
        try { resize(width, height); }
        catch (LinkageError e) { nativeError("resize", e); }
        catch (RuntimeException e) { nativeError("resize", e); }
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        // Loop infinito de desenho (chamado a cada frame)
        if (!nativeReady || nativeFailed) return;
        try { step(); }
        catch (LinkageError e) { nativeError("step", e); }
        catch (RuntimeException e) { nativeError("step", e); }
    }

    @Override
    protected void onDetachedFromWindow() {
        super.onDetachedFromWindow();
        // Limpeza de memória quando o overlay fecha
        if (nativeReady && !nativeFailed) {
            try { imgui_Shutdown(); }
            catch (LinkageError e) { android.util.Log.e("ZUKEBR-STARTUP", "shutdown failed", e); }
        }
        nativeReady = false;
    }


    // --- TECLADO NATIVO (chamado pelo C++ : Keyboard.h) ---
    // Abre um AlertDialog com EditText : o teclado do aparelho substitui o
    // teclado do menu. Não bloqueia : o C++ consulta isInputDone() a cada frame
    // e lê getInputResult() quando o usuário confirma (OK) ou cancela.
    private static volatile boolean sInputDone = false;
    private static volatile String sInputResult = "";

    public static void showInputDialog(final String initial, final String hint) {
        sInputDone = false;
        sInputResult = (initial == null) ? "" : initial;
        final Context ctx = sContext;
        if (!(ctx instanceof Activity)) { sInputDone = true; return; }
        final Activity act = (Activity) ctx;

        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                try {
                    final String start = sInputResult;
                    final float density = act.getResources().getDisplayMetrics().density;
                    final int pad = (int)(18 * density);
                    final int red = Color.rgb(205, 20, 30);
                    final int dark = Color.rgb(15, 15, 17);
                    final EditText et = new EditText(act);
                    final LinearLayout layout = new LinearLayout(act);
                    layout.setOrientation(LinearLayout.VERTICAL);
                    layout.setPadding(pad, pad, pad, pad);
                    GradientDrawable panel = new GradientDrawable();
                    panel.setColor(Color.rgb(14, 14, 16));
                    panel.setCornerRadius(14 * density);
                    panel.setStroke(Math.max(1, (int)(1.5f * density)), red);
                    layout.setBackground(panel);

                    TextView title = new TextView(act);
                    title.setText("ZukeBR  •  Text Input");
                    title.setTextColor(Color.WHITE);
                    title.setTextSize(17);
                    title.setPadding(0, 0, 0, (int)(14 * density));
                    layout.addView(title);

                    et.setTextColor(Color.WHITE);
                    et.setHintTextColor(Color.GRAY);
                    et.setTextSize(16);
                    et.setSingleLine(true);
                    et.setSelectAllOnFocus(false);
                    et.setPadding((int)(12*density), (int)(10*density), (int)(12*density), (int)(10*density));
                    GradientDrawable inputBg = new GradientDrawable();
                    inputBg.setColor(dark);
                    inputBg.setCornerRadius(8 * density);
                    inputBg.setStroke(Math.max(1, (int)density), red);
                    et.setBackground(inputBg);
                    boolean numeric = start.length() > 0;
                    for (int i = 0; i < start.length(); i++) {
                        char c = start.charAt(i);
                        if (!(c >= '0' && c <= '9') && !(i == 0 && c == '-')) { numeric = false; break; }
                    }
                    et.setInputType(numeric
                            ? (InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED)
                            : InputType.TYPE_CLASS_TEXT);
                    et.setText(start);
                    et.setHint(hint != null && hint.length() > 0 ? hint : "Enter text here...");
                    et.setSelection(et.getText().length());
                    layout.addView(et, new LinearLayout.LayoutParams(-1, -2));

                    LinearLayout actions = new LinearLayout(act);
                    actions.setOrientation(LinearLayout.HORIZONTAL);
                    actions.setPadding(0, (int)(14*density), 0, 0);
                    final Button cancel = new Button(act);
                    final Button confirm = new Button(act);
                    cancel.setText("Cancel");
                    confirm.setText("Confirm");
                    cancel.setTextColor(Color.WHITE);
                    confirm.setTextColor(Color.WHITE);
                    cancel.setTextSize(14);
                    confirm.setTextSize(14);
                    cancel.setMinHeight(0);
                    confirm.setMinHeight(0);
                    cancel.setMinimumHeight(0);
                    confirm.setMinimumHeight(0);
                    GradientDrawable cancelBg = new GradientDrawable();
                    cancelBg.setColor(dark);
                    cancelBg.setCornerRadius(8*density);
                    cancelBg.setStroke(Math.max(1, (int)density), red);
                    cancel.setBackground(cancelBg);
                    GradientDrawable confirmBg = new GradientDrawable();
                    confirmBg.setColor(Color.rgb(155, 5, 15));
                    confirmBg.setCornerRadius(8*density);
                    confirmBg.setStroke(Math.max(1, (int)density), red);
                    confirm.setBackground(confirmBg);
                    LinearLayout.LayoutParams leftParams = new LinearLayout.LayoutParams(0, (int)(44*density), 1f);
                    leftParams.rightMargin = (int)(8*density);
                    LinearLayout.LayoutParams rightParams = new LinearLayout.LayoutParams(0, (int)(44*density), 1f);
                    rightParams.leftMargin = (int)(8*density);
                    actions.addView(cancel, leftParams);
                    actions.addView(confirm, rightParams);
                    layout.addView(actions);

                    final AlertDialog dlg = new AlertDialog.Builder(act)
                            .setView(layout)
                            .setOnCancelListener(new DialogInterface.OnCancelListener() {
                                @Override public void onCancel(DialogInterface d) {
                                    sInputResult = start;
                                    sInputDone = true;
                                }
                            }).create();
                    cancel.setOnClickListener(new android.view.View.OnClickListener() {
                        @Override public void onClick(android.view.View v) {
                            sInputResult = start;
                            sInputDone = true;
                            dlg.dismiss();
                        }
                    });
                    confirm.setOnClickListener(new android.view.View.OnClickListener() {
                        @Override public void onClick(android.view.View v) {
                            sInputResult = et.getText().toString();
                            sInputDone = true;
                            dlg.dismiss();
                        }
                    });
                    dlg.show();
                    if (dlg.getWindow() != null) {
                        android.view.Window window = dlg.getWindow();
                        window.setBackgroundDrawableResource(android.R.color.transparent);
                        window.setGravity(Gravity.TOP | Gravity.CENTER_HORIZONTAL);
                        WindowManager.LayoutParams attrs = window.getAttributes();
                        attrs.width = (int)(act.getResources().getDisplayMetrics().widthPixels * 0.88f);
                        attrs.y = (int)(24 * act.getResources().getDisplayMetrics().density);
                        window.setAttributes(attrs);
                        window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE |
                                WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
                    }
                    et.requestFocus();
                    InputMethodManager imm = (InputMethodManager) act.getSystemService(Context.INPUT_METHOD_SERVICE);
                    if (imm != null) imm.showSoftInput(et, InputMethodManager.SHOW_IMPLICIT);
                } catch (Throwable t) {
                    // Diálogo impossível (Activity encerrando...) : devolve o texto inicial.
                    sInputDone = true;
                }
            }
        });
    }

    public static boolean isInputDone() { return sInputDone; }

    public static String getInputResult() {
        sInputDone = false;
        return sInputResult;
    }

    // Invisible Android IME bridge: text remains visible in the ImGui field.
    // Android EditText owns selection, composing text, delete, paste and cursor movement.
    private static EditText sInlineEditor;
    private static volatile String sInlineText = "";
    private static volatile boolean sInlineDone = true;
    private static volatile boolean sInlineActive = false;
    private static volatile int sInlineRevision = 0;

    public static void openInlineKeyboard(final String initial) {
        final Context ctx = sContext;
        if (!(ctx instanceof Activity)) return;
        final Activity act = (Activity) ctx;
        sInlineText = initial == null ? "" : initial;
        sInlineDone = false;
        sInlineActive = true;
        sInlineRevision++;
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override public void run() {
                if (!sInlineActive) return;
                try {
                    if (sInlineEditor != null && sInlineEditor.getParent() instanceof android.view.ViewGroup)
                        ((android.view.ViewGroup)sInlineEditor.getParent()).removeView(sInlineEditor);
                    final EditText editor = new EditText(act);
                    sInlineEditor = editor;
                    editor.setSingleLine(true);
                    editor.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
                    editor.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_DONE);
                    editor.setText(sInlineText);
                    editor.setSelection(editor.length());
                    editor.setAlpha(0f);
                    editor.setBackgroundColor(Color.TRANSPARENT);
                    editor.addTextChangedListener(new android.text.TextWatcher() {
                        @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
                        @Override public void onTextChanged(CharSequence s, int start, int before, int count) {
                            sInlineText = s.toString();
                            sInlineRevision++;
                        }
                        @Override public void afterTextChanged(android.text.Editable e) {}
                    });
                    editor.setOnEditorActionListener(new TextView.OnEditorActionListener() {
                        @Override public boolean onEditorAction(TextView v, int actionId, android.view.KeyEvent event) {
                            if (actionId == android.view.inputmethod.EditorInfo.IME_ACTION_DONE ||
                                (event != null && event.getKeyCode() == android.view.KeyEvent.KEYCODE_ENTER)) {
                                closeInlineKeyboard(); return true;
                            }
                            return false;
                        }
                    });
                    android.view.ViewGroup root = (android.view.ViewGroup)act.getWindow().getDecorView();
                    android.widget.FrameLayout.LayoutParams lp = new android.widget.FrameLayout.LayoutParams(1, 1);
                    lp.gravity = Gravity.TOP | Gravity.LEFT;
                    root.addView(editor, lp);
                    editor.requestFocus();
                    editor.postDelayed(new Runnable() {
                        @Override public void run() {
                            if (sInlineActive && sInlineEditor == editor) {
                                InputMethodManager imm = (InputMethodManager)act.getSystemService(Context.INPUT_METHOD_SERVICE);
                                if (imm != null) imm.showSoftInput(editor, InputMethodManager.SHOW_IMPLICIT);
                            }
                        }
                    }, 120);
                } catch (Throwable t) { sInlineDone = true; sInlineActive = false; }
            }
        });
    }

    public static String getInlineKeyboardText() { return sInlineText; }
    public static int getInlineKeyboardRevision() { return sInlineRevision; }
    public static boolean isInlineKeyboardDone() { return sInlineDone; }
    public static void closeInlineKeyboard() {
        sInlineActive = false;
        sInlineDone = true;
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override public void run() {
                EditText editor = sInlineEditor;
                sInlineEditor = null;
                if (editor != null) {
                    sInlineText = editor.getText().toString();
                    sInlineRevision++;
                    InputMethodManager imm = (InputMethodManager)editor.getContext().getSystemService(Context.INPUT_METHOD_SERVICE);
                    if (imm != null) imm.hideSoftInputFromWindow(editor.getWindowToken(), 0);
                    if (editor.getParent() instanceof android.view.ViewGroup)
                        ((android.view.ViewGroup)editor.getParent()).removeView(editor);
                }
            }
        });
    }

    // --- PRESSE-PAPIERS (clavier ZUKE BR : copier / coller) ---
    public static void setClipboardText(final String text) {
        final ClipboardManager cm = sClipboard;
        if (cm == null || text == null) return;
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                try {
                    cm.setPrimaryClip(ClipData.newPlainText("ZukeBR", text));
                } catch (Throwable t) {
                    // presse-papiers indisponible : le menu garde sa copie interne
                }
            }
        });
    }

    public static String getClipboardText() {
        final ClipboardManager cm = sClipboard;
        if (cm == null) return "";
        try {
            if (!cm.hasPrimaryClip()) return "";
            ClipData data = cm.getPrimaryClip();
            if (data == null || data.getItemCount() == 0) return "";
            CharSequence value = data.getItemAt(0).coerceToText(sContext);
            return value == null ? "" : value.toString();
        } catch (Throwable t) {
            return "";
        }
    }

    // --- FUNÇÕES NATIVAS (Ponte para o native-lib.cpp) ---
    // Estas declarações DEVEM bater exatamente com os nomes no C++

    public static native void init();
    public static native void resize(int width, int height);
    public static native void step();
    public static native void imgui_Shutdown();

    // Função para enviar o toque para o ImGui
    public static native void MotionEventClick(boolean down, float x, float y);

    // Move a "souris" sans changer l'etat du bouton (ancre pour le scroll 2 doigts)
    public static native void MotionEventPos(float x, float y);

    // Legacy wheel entry point, kept for existing callers (delta = notches).
    public static native void MotionEventScroll(float delta);

    // Touch gestures: screen coordinates, stable pointer selected in MainActivity.
    public static native void MotionEventTouch(int action, int fingers, float x, float y, float slop);

    // Physical mouse / emulator / trackpad: both scroll axes at the pointer.
    public static native void MotionEventWheel(float x, float y, float horizontal, float vertical);

    // Função para pegar a posição da janela ("x|y|w|h") para a hitbox dinâmica
    public static native String getWindowRect();
}
