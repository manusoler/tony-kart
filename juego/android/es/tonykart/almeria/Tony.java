package es.tonykart.almeria;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.hardware.input.InputManager;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.util.Base64;
import android.util.Log;
import android.view.Choreographer;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import javax.microedition.khronos.egl.EGL10;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.egl.EGLDisplay;
import javax.microedition.khronos.opengles.GL10;

@SuppressWarnings("deprecation")
public final class Tony extends Activity {
    static { System.loadLibrary("tony"); }
    private static native boolean init(byte[] state, byte[] replays);
    private static native void size(int w, int h, int left, int right, int top, int bottom);
    private static native byte[] render();
    private static native boolean needsFrame();
    private static native void clock(long nanos);
    private static native int lag(long expected);
    private static native boolean awake();
    private static native void touch(int action, int id, float x, float y);
    private static native void key(int code, boolean down);
    private static native boolean back();
    private static native byte[] paused();
    private static native byte[] ghosts();
    private static native void pcm(short[] block);
    private static native void quiet();

    private static final String TAG = "TonyKart";
    // Mismo orden que Key en juego.h.
    private static final int LEFT = 0, RIGHT = 1, UP = 2, DOWN = 3, ACCEPT = 4, CANCEL = 5, DRIFT = 6,
                             BRAKE = 7, GAS = 8, ITEM = 9, PAUSE = 10, MAIN = 11;
    private final boolean[] stick = new boolean[6];
    private static int keyOf(int code) {
        switch (code) {
            case KeyEvent.KEYCODE_DPAD_LEFT:
            case KeyEvent.KEYCODE_A:
                return LEFT;
            case KeyEvent.KEYCODE_DPAD_RIGHT:
            case KeyEvent.KEYCODE_D:
                return RIGHT;
            case KeyEvent.KEYCODE_DPAD_UP:
            case KeyEvent.KEYCODE_W:
                return UP;
            case KeyEvent.KEYCODE_DPAD_DOWN:
            case KeyEvent.KEYCODE_S:
                return DOWN;
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_NUMPAD_ENTER:
            case KeyEvent.KEYCODE_DPAD_CENTER:
                return ACCEPT;
            // Acepta en los menús. En carrera usa el objeto o, con aceleración manual, acelera.
            case KeyEvent.KEYCODE_BUTTON_A:
                return MAIN;
            case KeyEvent.KEYCODE_BUTTON_B:
                return CANCEL;
            case KeyEvent.KEYCODE_SPACE:
            case KeyEvent.KEYCODE_BUTTON_X:
            case KeyEvent.KEYCODE_BUTTON_R1:
            // Algunos mandos envían el gatillo derecho como botón y otros como eje: misma función.
            case KeyEvent.KEYCODE_BUTTON_R2:
                return DRIFT;
            case KeyEvent.KEYCODE_BUTTON_L2:
                return BRAKE;
            case KeyEvent.KEYCODE_BUTTON_Y:
            case KeyEvent.KEYCODE_BUTTON_L1:
            case KeyEvent.KEYCODE_E:
                return ITEM;
            case KeyEvent.KEYCODE_ESCAPE:
            case KeyEvent.KEYCODE_BUTTON_START:
            case KeyEvent.KEYCODE_P:
                return PAUSE;
            default:
                return -1;
        }
    }
    private void press(final int code, final boolean down) {
        view.queueEvent(() -> {
            key(code, down);
            // En carrera el siguiente fotograma ya está pedido por el refresco de pantalla.
            if (!view.animating)
                view.requestRender();
        });
    }
    // Teclado y mando. El resto de teclas, como el volumen o «atrás», siguen su curso.
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        int code = keyOf(event.getKeyCode());
        if (code < 0 || view == null)
            return super.dispatchKeyEvent(event);
        if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0)
            press(code, true);
        else if (event.getAction() == KeyEvent.ACTION_UP)
            press(code, false);
        return true;
    }
    // Un mando que se apaga o se desconecta con la palanca desviada no envía el regreso al centro.
    private void center() {
        final int[] codes = {LEFT, RIGHT, UP, DOWN, DRIFT, BRAKE};
        for (int slot = 0; slot < codes.length; slot++)
            axis(slot, codes[slot], false);
    }
    private final InputManager.InputDeviceListener devices = new InputManager.InputDeviceListener() {
        @Override
        public void onInputDeviceAdded(int id) {}
        @Override
        public void onInputDeviceChanged(int id) {}
        @Override
        public void onInputDeviceRemoved(int id) {
            if (view != null)
                center();
        }
    };
    private void axis(int slot, int code, boolean down) {
        if (stick[slot] != down) {
            stick[slot] = down;
            press(code, down);
        }
    }
    // La cruceta y la palanca izquierda giran. Los gatillos derrapan y frenan.
    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (view == null || (event.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK)
            return super.dispatchGenericMotionEvent(event);
        if (event.getAction() == MotionEvent.ACTION_CANCEL) {
            center();
            return true;
        }
        if (event.getAction() != MotionEvent.ACTION_MOVE)
            return super.dispatchGenericMotionEvent(event);
        float hatX = event.getAxisValue(MotionEvent.AXIS_HAT_X), hatY = event.getAxisValue(MotionEvent.AXIS_HAT_Y);
        float x = Math.abs(hatX) > .5f ? hatX : event.getAxisValue(MotionEvent.AXIS_X);
        // La palanca en vertical necesita más recorrido, para no frenar al girar.
        float y = Math.abs(hatY) > .5f ? hatY : event.getAxisValue(MotionEvent.AXIS_Y) * .62f;
        float right = Math.max(event.getAxisValue(MotionEvent.AXIS_RTRIGGER), event.getAxisValue(MotionEvent.AXIS_GAS));
        float left = Math.max(event.getAxisValue(MotionEvent.AXIS_LTRIGGER), event.getAxisValue(MotionEvent.AXIS_BRAKE));
        axis(0, LEFT, x < -.5f);
        axis(1, RIGHT, x > .5f);
        axis(2, UP, y < -.5f);
        axis(3, DOWN, y > .5f);
        axis(4, DRIFT, right > .5f);
        axis(5, BRAKE, left > .5f);
        return true;
    }
    private SharedPreferences prefs, replays;
    private Motor view;
    private volatile Thread audio;
    private volatile boolean active;
    private volatile boolean focused;
    private boolean running;
    private long previousFrame;
    private volatile long frameTime;
    private long frameGap = 8333333L;
    private int paceCheck;
    private volatile float requested;
    // Intervalo esperado entre imágenes y refrescos de más que pide el motor si no se sostiene.
    private volatile long expected;
    private volatile int extra;
    // Ritmos de dibujo, del normal al más bajo, para una pantalla cuyo modo más rápido es top.
    // El normal queda entre 60 y 120 imágenes por segundo. Si el dispositivo no lo sostiene se
    // baja un escalón: primero a 60 si la pantalla tiene ese modo (a 90 Hz, mejor 60 que 45) y
    // después a la mitad, nunca por debajo de 30.
    static float[] ladder(float top, boolean sixty) {
        float base = top / Math.max(1, (int)(top / 60f + .01f));
        float[] steps = {base, sixty && base > 61f ? 60f : 0f, base / 2f, sixty && base > 61f ? 30f : 0f};
        float[] out = new float[steps.length];
        int count = 0;
        for (int pass = 0; pass < steps.length; pass++) {
            // De mayor a menor, sin repetir.
            float best = 0f;
            for (float step : steps)
                if (step >= 29.5f && step > best && (count == 0 || step < out[count - 1] - .5f))
                    best = step;
            if (best == 0f)
                break;
            out[count++] = best;
        }
        return java.util.Arrays.copyOf(out, count);
    }
    private void pace() {
        // El ritmo del modo de pantalla, no el que el sistema ya limita para esta ventana:
        // si no, la propia petición de menos imágenes se tomaría por el ritmo de la pantalla.
        Display display = getWindowManager().getDefaultDisplay();
        Display.Mode current = display.getMode();
        float hz = current.getRefreshRate();
        if (!(hz >= 30f && hz <= 480f))
            hz = 60f;
        // El modo más rápido con esta resolución, y si hay uno de 60 Hz al que bajar.
        float top = hz;
        boolean sixty = Math.abs(hz - 60f) < 1f;
        for (Display.Mode mode : display.getSupportedModes()) {
            if (mode.getPhysicalWidth() != current.getPhysicalWidth() ||
                mode.getPhysicalHeight() != current.getPhysicalHeight())
                continue;
            float rate = mode.getRefreshRate();
            if (rate > top && rate <= 480f)
                top = rate;
            sixty |= Math.abs(rate - 60f) < 1f;
        }
        float[] steps = ladder(top, sixty);
        float target = steps[Math.min(extra, steps.length - 1)];
        // Un fotograma cada n refrescos del modo actual. Si el sistema no cambia de modo al
        // pedírselo, se saltan los refrescos que hagan falta.
        int n = Math.max(1, Math.round(hz / target));
        while (n > 1 && hz / n < 29.5f)
            n--;
        long period = (long)(1e9 / hz);
        expected = n * period;
        frameGap = n * period - period / 2;
        // Si se salta refrescos, se le dice al sistema el ritmo real. Así puede bajar el
        // refresco de la pantalla, sin parpadeo, en lugar de repetir cada imagen.
        // Al volver a dibujar en cada refresco se retira la petición (0 = sin preferencia).
        float rate = target < top - .5f ? target : 0f;
        if (Build.VERSION.SDK_INT >= 30 && view != null && Math.abs(rate - requested) > .5f) {
            try {
                Surface surface = view.getHolder().getSurface();
                if (surface != null && surface.isValid()) {
                    surface.setFrameRate(rate, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
                    requested = rate;
                    // El sistema puede cambiar de modo enseguida: se vuelve a mirar en unos refrescos.
                    paceCheck = 108;
                }
            } catch (RuntimeException ex) {
                Log.w(TAG, "No se ha podido indicar el ritmo de dibujo.", ex);
            }
        }
    }
    private final Choreographer.FrameCallback frame = new Choreographer.FrameCallback() {
        @Override
        public void doFrame(long now) {
            if (!running)
                return;
            if (++paceCheck >= 120) {
                paceCheck = 0;
                pace();
            }
            if (focused && view.animating && now - previousFrame >= frameGap) {
                frameTime = now;
                view.requestRender();
                previousFrame = now;
            }
            Choreographer.getInstance().postFrameCallback(this);
        }
    };
    // Las trazadas de los fantasmas van en su propio fichero, que solo se reescribe al batir
    // un récord. Se encolan antes que el perfil, que ya no las lleva.
    private void save(byte[] snapshot) {
        byte[] runs = ghosts();
        if (runs != null)
            replays.edit().putString("fantasmas", Base64.encodeToString(runs, Base64.NO_WRAP)).apply();
        if (snapshot != null)
            prefs.edit().putString("progreso", Base64.encodeToString(snapshot, Base64.NO_WRAP)).apply();
    }

    private static byte[] load(SharedPreferences from, String key) {
        try {
            String state = from.getString(key, "");
            if (state != null && state.length() <= 1800000)
                return Base64.decode(state, Base64.NO_WRAP);
        } catch (IllegalArgumentException | ClassCastException ignored) {
            Log.w(TAG, "Se ha descartado un guardado ilegible.");
        }
        return new byte[0];
    }

    @Override
    public void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        prefs = getSharedPreferences("tony", MODE_PRIVATE);
        replays = getSharedPreferences("tony-fantasmas", MODE_PRIVATE);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams params = getWindow().getAttributes();
            params.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(params);
        }
        view = new Motor();
        setContentView(view);
        immersive();
    }
    private void immersive() {
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                c.hide(WindowInsets.Type.systemBars());
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
    }
    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        focused = hasFocus;
        if (hasFocus)
            immersive();
        else if (running && view != null) {
            // El motor suelta las teclas al pausar: la palanca mantenida debe volver a enviarse.
            java.util.Arrays.fill(stick, false);
            view.queueEvent(() -> {
                save(paused());
                view.requestRender();
            });
        }
    }
    @Override
    protected void onResume() {
        super.onResume();
        view.onResume();
        view.requestRender();
        running = true;
        pace();
        Choreographer.getInstance().postFrameCallback(frame);
        InputManager input = (InputManager) getSystemService(INPUT_SERVICE);
        if (input != null)
            input.registerInputDeviceListener(devices, null);
        active = true;
        audio = new Thread(this::stream, "Sonido");
        audio.start();
        immersive();
    }
    @Override
    protected void onPause() {
        InputManager input = (InputManager) getSystemService(INPUT_SERVICE);
        if (input != null)
            input.unregisterInputDeviceListener(devices);
        java.util.Arrays.fill(stick, false);
        running = false;
        active = false;
        Choreographer.getInstance().removeFrameCallback(frame);
        view.queueEvent(() -> save(paused()));
        view.onPause();
        if (audio != null) {
            try {
                audio.join(350);
            } catch (InterruptedException ex) {
                Thread.currentThread().interrupt();
            }
            audio = null;
        }
        super.onPause();
    }
    @Override
    public void onBackPressed() {
        view.queueEvent(() -> {
            if (back())
                runOnUiThread(this::finish);
            view.requestRender();
        });
    }
    // Con «fast» se pide la ruta de baja latencia de Android y un búfer de dos bloques.
    private static AudioTrack open(int hz, int frames, boolean fast) {
        try {
            int min =
                AudioTrack.getMinBufferSize(hz, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            if (min < 0)
                return null;
            AudioTrack.Builder builder =
                new AudioTrack.Builder()
                    .setAudioAttributes(new AudioAttributes.Builder()
                                            .setUsage(AudioAttributes.USAGE_GAME)
                                            .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                                            .build())
                    .setAudioFormat(new AudioFormat.Builder()
                                        .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                                        .setSampleRate(hz)
                                        .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                                        .build())
                    .setBufferSizeInBytes(Math.max(frames * (fast ? 4 : 8), min))
                    .setTransferMode(AudioTrack.MODE_STREAM);
            if (fast && Build.VERSION.SDK_INT >= 26)
                builder.setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY);
            AudioTrack track = builder.build();
            if (track.getState() == AudioTrack.STATE_INITIALIZED)
                return track;
            track.release();
        } catch (RuntimeException ex) {
            Log.w(TAG, "Salida de sonido no disponible a " + hz + " Hz", ex);
        }
        return null;
    }
    private void stream() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
        // Si el sistema invalida la salida, se reabre en lugar de dejar el juego mudo.
        for (int attempt = 0; attempt < 6 && active && audio == Thread.currentThread(); attempt++) {
            if (!play(attempt == 0))
                return;
            try {
                Thread.sleep(250);
            } catch (InterruptedException ex) {
                return;
            }
        }
    }
    // Devuelve true si la salida falló al escribir y conviene abrir otra.
    private boolean play(boolean fast) {
        final int hz = 24000;
        AudioTrack track = null;
        try {
            // La ruta rápida exige la frecuencia del dispositivo. Si es de 48 kHz se entrega
            // cada muestra del motor dos veces, interpolada.
            boolean twice = false;
            if (fast && Build.VERSION.SDK_INT >= 26) {
                AudioManager manager = (AudioManager)getSystemService(AUDIO_SERVICE);
                twice = manager != null &&
                        "48000".equals(manager.getProperty(AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE));
                if (twice)
                    track = open(48000, 768, true);
            }
            if (track == null) {
                twice = false;
                track = open(hz, 384, false);
            }
            if (track == null)
                return false;
            short[] block = new short[384], zeros = new short[twice ? 768 : 384];
            short[] wide = twice ? new short[768] : null;
            short last = 0;
            quiet();
            track.play();
            while (active && audio == Thread.currentThread()) {
                boolean audible = focused;
                short[] out = zeros;
                if (audible) {
                    pcm(block);
                    out = block;
                    if (twice) {
                        for (int i = 0; i < block.length; i++) {
                            wide[2 * i] = (short)((last + block[i]) >> 1);
                            wide[2 * i + 1] = block[i];
                            last = block[i];
                        }
                        out = wide;
                    }
                } else
                    last = 0;
                if (track.write(out, 0, out.length, AudioTrack.WRITE_BLOCKING) < 0)
                    return true;
            }
        } catch (RuntimeException ex) {
            Log.w(TAG, "Sonido no disponible", ex);
        } finally {
            if (track != null)
                track.release();
        }
        return false;
    }

    private final class Motor extends GLSurfaceView implements GLSurfaceView.Renderer {
        private volatile boolean animating = true;
        private boolean screenOn;
        private volatile int left, right, top, bottom;
        private int surfaceW, surfaceH;
        Motor() {
            super(Tony.this);
            setEGLContextClientVersion(3);
            setEGLConfigChooser(Tony::selectConfig);
            setPreserveEGLContextOnPause(true);
            setRenderer(this);
            setRenderMode(RENDERMODE_WHEN_DIRTY);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }
        @Override
        public WindowInsets onApplyWindowInsets(WindowInsets insets) {
            if (Build.VERSION.SDK_INT >= 28) {
                DisplayCutout cut = insets.getDisplayCutout();
                left = cut == null ? 0 : cut.getSafeInsetLeft();
                right = cut == null ? 0 : cut.getSafeInsetRight();
                top = cut == null ? 0 : cut.getSafeInsetTop();
                bottom = cut == null ? 0 : cut.getSafeInsetBottom();
                queueEvent(this::layoutGame);
            }
            return super.onApplyWindowInsets(insets);
        }
        @Override
        protected void onSizeChanged(int width, int height, int oldW, int oldH) {
            super.onSizeChanged(width, height, oldW, oldH);
            if (width > 0 && height > 0) {
                float scale = Math.min(1f, Math.min(1800f / width, 864f / height));
                getHolder().setFixedSize(Math.round(width * scale), Math.round(height * scale));
            }
        }
        private void layoutGame() {
            float sx = surfaceW / (float)Math.max(1, getWidth());
            float sy = surfaceH / (float)Math.max(1, getHeight());
            if (surfaceW > 0 && surfaceH > 0)
                size(surfaceW, surfaceH, Math.round(left * sx), Math.round(right * sx), Math.round(top * sy),
                     Math.round(bottom * sy));
        }
        private boolean ready, reported;
        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            // Una superficie nueva no conserva el ritmo de dibujo pedido.
            requested = 0;
            ready = init(load(prefs, "progreso"), load(replays, "fantasmas"));
            if (!ready) {
                runOnUiThread(() -> {
                    if (!isFinishing())
                        new AlertDialog.Builder(Tony.this)
                            .setMessage("No se ha podido iniciar el modo 3D de este dispositivo.")
                            .setPositiveButton("Cerrar", (dialog, which) -> finish())
                            .show();
                });
            }
        }
        @Override
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            surfaceW = width;
            surfaceH = height;
            layoutGame();
            // Al volver de segundo plano la superficie es nueva aunque el contexto se conserve.
            requested = 0;
            runOnUiThread(Tony.this::pace);
        }
        @Override
        public void onDrawFrame(GL10 gl) {
            Tony.clock(frameTime);
            save(render());
            final int level = Tony.lag(expected);
            if (level != extra) {
                extra = level;
                Log.i(TAG, "Refrescos de más por imagen en carrera: " + level + ".");
                runOnUiThread(Tony.this::pace);
            }
            // La portada ya está en pantalla: marca para medir el arranque completo.
            if (ready && !reported) {
                reported = true;
                runOnUiThread(Tony.this::reportFullyDrawn);
            }
            animating = Tony.needsFrame();
            // Fuera de la carrera rige el tiempo de espera de pantalla del sistema.
            final boolean on = Tony.awake();
            if (on != screenOn) {
                screenOn = on;
                runOnUiThread(() -> setKeepScreenOn(on));
            }
        }
        private void input(MotionEvent event, int action, int index) {
            final int id = event.getPointerId(index);
            final float x = event.getX(index) / Math.max(1, getWidth());
            final float y = event.getY(index) / Math.max(1, getHeight());
            queueEvent(() -> {
                touch(action, id, x, y);
                if (!animating)
                    requestRender();
            });
        }
        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int index = event.getActionIndex();
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                case MotionEvent.ACTION_POINTER_DOWN:
                    input(event, 0, index);
                    break;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_POINTER_UP:
                    input(event, 1, index);
                    break;
                case MotionEvent.ACTION_MOVE:
                    for (int i = 0; i < event.getPointerCount(); i++)
                        input(event, 2, i);
                    break;
                case MotionEvent.ACTION_CANCEL:
                    queueEvent(() -> {
                        touch(3, 0, 0, 0);
                        requestRender();
                    });
                    break;
            }
            return true;
        }
    }
    private static EGLConfig selectConfig(EGL10 egl, EGLDisplay display) {
        for (int depth : new int[] {24, 16}) {
            for (int samples : new int[] {4, 2, 0}) {
                int[] attributes = {EGL10.EGL_RENDERABLE_TYPE,
                                    0x0040,
                                    EGL10.EGL_SURFACE_TYPE,
                                    EGL10.EGL_WINDOW_BIT,
                                    EGL10.EGL_RED_SIZE,
                                    8,
                                    EGL10.EGL_GREEN_SIZE,
                                    8,
                                    EGL10.EGL_BLUE_SIZE,
                                    8,
                                    EGL10.EGL_DEPTH_SIZE,
                                    depth,
                                    EGL10.EGL_SAMPLE_BUFFERS,
                                    samples > 0 ? 1 : 0,
                                    EGL10.EGL_SAMPLES,
                                    samples,
                                    EGL10.EGL_NONE};
                int[] number = new int[1];
                EGLConfig[] cfg = new EGLConfig[64];
                if (!egl.eglChooseConfig(display, attributes, cfg, cfg.length, number) || number[0] <= 0)
                    continue;
                // EGL ordena primero las de más bits de color: se busca la de 8 exactos.
                int[] value = new int[1];
                for (int i = 0; i < number[0] && i < cfg.length; i++) {
                    boolean exact = true;
                    for (int name : new int[] {EGL10.EGL_RED_SIZE, EGL10.EGL_GREEN_SIZE, EGL10.EGL_BLUE_SIZE})
                        exact &= egl.eglGetConfigAttrib(display, cfg[i], name, value) && value[0] == 8;
                    if (exact)
                        return cfg[i];
                }
                return cfg[0];
            }
        }
        EGLConfig[] fallback = new EGLConfig[1];
        int[] found = new int[1];
        int[] attrs = {EGL10.EGL_DEPTH_SIZE, 16, EGL10.EGL_RENDERABLE_TYPE, 0x0040, EGL10.EGL_NONE};
        if (!egl.eglChooseConfig(display, attrs, fallback, 1, found) || found[0] <= 0)
            return null;
        return fallback[0];
    }
}
