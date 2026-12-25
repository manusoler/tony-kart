package es.tonykart.almeria;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.graphics.Rect;
import android.hardware.input.InputManager;
import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.os.SystemClock;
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
import android.widget.FrameLayout;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;
import java.util.Collections;
import java.util.concurrent.locks.LockSupport;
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
    private static native boolean unreadable();
    private static native byte[] paused();
    private static native byte[] ghosts();
    private static native void pcm(short[] block);
    private static native void quiet(int other);
    private static native void yield(boolean other);
    private static native boolean muted();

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
    // Controles que mantienen pulsada cada función. Dos pueden hacer lo mismo, como R1 y el gatillo:
    // soltar uno no la suelta si el otro sigue apretado.
    private final Map<Long, Integer> holding = new HashMap<>();
    private static long source(int device, int key) {
        return (long)device << 32 | key;
    }
    private void press(long source, final int code, final boolean down) {
        if (down)
            holding.put(source, code);
        else if (holding.remove(source) != null && holding.containsValue(code))
            return;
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
        // Android convierte los botones de mando que nadie atiende en «aceptar»: hundir la palanca
        // al girar gastaría el objeto. Inicio y Select sí siguen su curso.
        if (code < 0 && KeyEvent.isGamepadButton(event.getKeyCode()) &&
            event.getKeyCode() != KeyEvent.KEYCODE_BUTTON_MODE &&
            event.getKeyCode() != KeyEvent.KEYCODE_BUTTON_SELECT)
            return true;
        if (code < 0 || view == null)
            return super.dispatchKeyEvent(event);
        player = event.getDeviceId();
        if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0)
            press(source(player, event.getKeyCode()), code, true);
        else if (event.getAction() == KeyEvent.ACTION_UP)
            press(source(player, event.getKeyCode()), code, false);
        return true;
    }
    // Un mando que se apaga o se desconecta con la palanca desviada no envía el regreso al centro.
    private void center() {
        final int[] codes = {LEFT, RIGHT, UP, DOWN, DRIFT, BRAKE};
        for (int slot = 0; slot < codes.length; slot++)
            axis(slot, codes[slot], 0);
    }
    private final InputManager.InputDeviceListener devices = new InputManager.InputDeviceListener() {
        @Override
        public void onInputDeviceAdded(int id) {}
        @Override
        public void onInputDeviceChanged(int id) {}
        @Override
        public void onInputDeviceRemoved(int id) {
            if (view == null)
                return;
            // También cuenta si aún mantenía la palanca, aunque lo último fuera un toque.
            boolean driving = id == player;
            if (id == pad) {
                for (boolean down : stick)
                    driving |= down;
                center();
                pad = -1;
            }
            // Sus botones tampoco avisan de que ya no están pulsados.
            for (long source : holding.keySet().toArray(new Long[0]))
                if (source >= 0 && source >> 32 == id)
                    press(source, holding.get(source), false);
            // Se fue el mando con el que se jugaba: la carrera espera, como al perder el foco.
            if (driving) {
                player = -1;
                view.queueEvent(() -> {
                    save(paused());
                    view.requestRender();
                });
            }
        }
    };
    // Mando o teclado de la última pulsación; -1 si lo último fue un toque.
    private int player = -1;
    // Mando dueño de la palanca y los gatillos: otro conectado no los suelta por moverse un poco.
    private int pad = -1;
    // Se pulsa al pasar de la mitad y se suelta algo antes: el temblor de la palanca no repite.
    private void axis(int slot, int code, float value) {
        final boolean down = value > (stick[slot] ? .4f : .5f);
        if (stick[slot] != down) {
            stick[slot] = down;
            press(-1 - slot, code, down);
        }
    }
    // La cruceta y la palanca izquierda giran. Los gatillos derrapan y frenan.
    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (view == null || (event.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK)
            return super.dispatchGenericMotionEvent(event);
        if (event.getAction() == MotionEvent.ACTION_CANCEL) {
            if (event.getDeviceId() == pad)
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
        final int id = event.getDeviceId();
        if (id != pad) {
            if (Math.max(Math.max(Math.abs(x), Math.abs(y)), Math.max(right, left)) <= .5f)
                return true;
            center();
            pad = id;
        }
        player = id;
        axis(0, LEFT, -x);
        axis(1, RIGHT, x);
        axis(2, UP, -y);
        axis(3, DOWN, y);
        axis(4, DRIFT, right);
        axis(5, BRAKE, left);
        return true;
    }
    private SharedPreferences prefs, replays;
    private Motor view;
    private View cover;
    private void uncover() {
        cover.setVisibility(View.GONE);
    }
    private volatile Thread audio;
    private volatile boolean active;
    private volatile boolean focused;
    private boolean running;
    private long previousFrame;
    private volatile long frameTime;
    private long frameGap = 8333333L;
    private int paceCheck, settle;
    private volatile float requested;
    // Intervalo esperado entre imágenes y refrescos de más que pide el motor si no se sostiene.
    private volatile long expected;
    private volatile int extra;
    // Ritmos de dibujo, del normal al más bajo, para una pantalla cuyo modo más rápido es top.
    // El normal queda entre 60 y 120 imágenes por segundo. Si el dispositivo no lo sostiene se
    // baja un escalón: primero a 60 si la pantalla tiene ese modo (a 90 Hz, mejor 60 que 45),
    // después a un tercio de la pantalla (40 a 120 Hz) y a la mitad, nunca por debajo de 30.
    static float[] ladder(float top, boolean sixty) {
        float base = top / Math.max(1, (int)(top / 60f + .01f));
        float third = top / 3f < 59.5f ? top / 3f : 0f;
        float[] steps = {base, sixty && base > 61f ? 60f : 0f, third, base / 2f, sixty && base > 61f ? 30f : 0f};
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
        // El ritmo normal no baja de 60 aunque la pantalla siga en otro modo.
        while (n > 1 && hz / n < (extra == 0 ? 59.5f : 29.5f))
            n--;
        long period = (long)(1e9 / hz);
        expected = n * period;
        frameGap = n * period - period / 2;
        // Si se salta refrescos, se le dice al sistema el ritmo real. Así puede bajar el
        // refresco de la pantalla, sin parpadeo, en lugar de repetir cada imagen.
        // Android 15 limita los juegos a 60 si no piden otro ritmo: con movimiento se pide también
        // el normal cuando es mayor. Con la pantalla quieta se retira (0 = sin preferencia) para
        // que el sistema pueda bajar el refresco.
        float rate = target < top - .5f || (target > 60.5f && view != null && view.animating) ? target : 0f;
        if (Build.VERSION.SDK_INT >= 30 && view != null && Math.abs(rate - requested) > .5f) {
            try {
                Surface surface = view.getHolder().getSurface();
                if (surface != null && surface.isValid()) {
                    surface.setFrameRate(rate, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
                    requested = rate;
                    // El sistema puede cambiar de modo enseguida: se vuelve a mirar en unos refrescos.
                    paceCheck = 108;
                    // Y otra vez cada poco durante dos segundos, por si tarda.
                    settle = 20;
                    follow();
                }
            } catch (RuntimeException ex) {
                Log.w(TAG, "No se ha podido indicar el ritmo de dibujo.", ex);
            }
        }
    }
    // Los refrescos solo se siguen mientras hay algo que animar: una pantalla quieta no despierta
    // al teléfono. Se retoman al volver a animar, al recuperar el foco y al reanudar.
    private boolean following;
    private void follow() {
        if (running && !following) {
            following = true;
            Choreographer.getInstance().postFrameCallback(frame);
        }
    }
    private final Choreographer.FrameCallback frame = new Choreographer.FrameCallback() {
        @Override
        public void doFrame(long now) {
            following = false;
            if (!running)
                return;
            if (++paceCheck >= 120) {
                paceCheck = settle > 0 ? 108 : 0;
                settle = Math.max(0, settle - 1);
                pace();
            }
            if (focused && view.animating)
                watchCalls(now);
            if (focused && view.animating && now - previousFrame >= frameGap) {
                frameTime = now;
                view.requestRender();
                previousFrame = now;
            }
            if ((focused && view.animating) || settle > 0)
                follow();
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

    // Un perfil que no se entiende (dañado o de una versión posterior) se aparta antes de que
    // el primer guardado lo sobrescriba.
    private void keepCopy() {
        try {
            prefs.edit().putString("progreso-ilegible", prefs.getString("progreso", "")).apply();
            Log.w(TAG, "El guardado no se ha podido leer: se conserva una copia.");
        } catch (ClassCastException ex) {
            Log.w(TAG, "El guardado no es un texto.", ex);
        }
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
        if (bundle == null)
            listened = false;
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
        // Hasta la primera imagen, la superficie del motor es un hueco negro: la tapa el color de la
        // pantalla de inicio.
        FrameLayout stage = new FrameLayout(this);
        cover = new View(this);
        cover.setBackgroundColor(0xff102541); // El de @color/arranque.
        stage.addView(view);
        stage.addView(cover);
        setContentView(stage);
        view.requestFocus();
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
        if (!hasFocus)
            strayed = true;
        if (hasFocus) {
            immersive();
            follow();
            LockSupport.unpark(audio);
        } else if (running && view != null) {
            interrupt();
        }
    }
    private void interrupt() {
        // El motor suelta las teclas al pausar: la palanca mantenida debe volver a enviarse.
        Arrays.fill(stick, false);
        holding.clear();
        view.queueEvent(() -> {
            save(paused());
            view.requestRender();
        });
    }
    // Una llamada llega como aviso flotante y no quita el foco. Se mira el modo de audio dos veces
    // por segundo mientras hay movimiento y solo pausa al empezar a sonar o al empezar a hablar:
    // quien ya está en una llamada puede jugar.
    private int callMode = AudioManager.MODE_NORMAL;
    private long callCheck;
    private int audioMode() {
        AudioManager manager = (AudioManager)getSystemService(AUDIO_SERVICE);
        return manager == null ? AudioManager.MODE_NORMAL : manager.getMode();
    }
    private void watchCalls(long now) {
        if (now - callCheck < 500000000L)
            return;
        callCheck = now;
        final int mode = audioMode();
        if (mode != callMode && (mode == AudioManager.MODE_RINGTONE || mode == AudioManager.MODE_IN_CALL ||
                                 mode == AudioManager.MODE_IN_COMMUNICATION))
            interrupt();
        callMode = mode;
    }
    @Override
    protected void onResume() {
        super.onResume();
        view.onResume();
        view.requestRender();
        running = true;
        callMode = audioMode();
        pace();
        follow();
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
        Arrays.fill(stick, false);
        holding.clear();
        running = false;
        active = false;
        Choreographer.getInstance().removeFrameCallback(frame);
        following = false;
        view.queueEvent(() -> save(paused()));
        view.onPause();
        if (audio != null) {
            // Corta la espera entre dos intentos de abrir la salida.
            audio.interrupt();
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
    protected void onStop() {
        // Quien sale puede volver con su propia música puesta: se mira otra vez.
        listened = false;
        super.onStop();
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
    // Si ya se ha mirado, en esta apertura, si sonaba otra música.
    private static volatile boolean listened;
    // Se ha perdido el foco sin salir, y desde la cortina se puede poner o quitar otra música.
    private volatile boolean strayed;
    // El hilo del sonido espera con la salida detenida.
    private volatile boolean asleep;
    private void stream() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
        // Si el sistema invalida la salida, se reabre en lugar de dejar el juego mudo.
        for (int attempt = 0; attempt < 6 && active && audio == Thread.currentThread(); attempt++) {
            final long opened = System.nanoTime();
            play(attempt == 0);
            // Al pausar, la interfaz espera a este hilo: se sale sin dormir.
            if (!active || audio != Thread.currentThread())
                return;
            // Si sonó un buen rato, el fallo es nuevo y vuelve a tener todos los intentos.
            if (System.nanoTime() - opened > 10000000000L)
                attempt = -1;
            try {
                Thread.sleep(250L * (Math.max(0, attempt) + 1));
            } catch (InterruptedException ex) {
                return;
            }
        }
    }
    // El sistema tarda en dar por cerrada la salida de una apertura anterior de este juego, y al
    // reabrirlo enseguida parecería música ajena: solo cuenta la que sigue sonando un segundo.
    private boolean otherMusic() {
        AudioManager manager = (AudioManager)getSystemService(AUDIO_SERVICE);
        for (int i = 0; manager != null && manager.isMusicActive(); i++) {
            if (i == 20)
                return true;
            try {
                Thread.sleep(50);
            } catch (InterruptedException ex) {
                // Se ha pausado antes de saberlo: se vuelve a mirar al regresar.
                listened = false;
                return false;
            }
        }
        return false;
    }
    // Muestras que se dejan en cola en la ruta rápida: dos bloques, y uno más por cada corte.
    private int queue = 1536;
    private void shorten(AudioTrack track, int frames) {
        final int set = track.setBufferSizeInFrames(frames);
        if (set > 0)
            queue = set;
    }
    // Vuelve cuando la salida falla, no se puede abrir o ya no hace falta.
    private void play(boolean fast) {
        final int hz = 24000;
        AudioTrack track = null;
        try {
            // Si al abrir el juego o volver a él ya sonaba otra música, la del juego calla y quedan los
            // efectos. Solo se mira una vez por visita: después podría confundirse con la salida propia.
            int other = -1;
            if (!listened) {
                listened = true;
                other = otherMusic() ? 1 : 0;
            }
            // Antes de abrir la salida: si falla, lo averiguado no se pierde.
            quiet(other);
            // La ruta rápida exige la frecuencia del dispositivo. Si es de 48 kHz se entrega
            // cada muestra del motor dos veces, interpolada.
            boolean twice = false;
            if (fast && Build.VERSION.SDK_INT >= 26) {
                AudioManager manager = (AudioManager)getSystemService(AUDIO_SERVICE);
                twice = manager != null &&
                        "48000".equals(manager.getProperty(AudioManager.PROPERTY_OUTPUT_SAMPLE_RATE));
                if (twice)
                    track = open(48000, 768, true);
                // El sistema da un búfer mayor y siempre va lleno: cada efecto sonaría más tarde.
                if (track != null)
                    shorten(track, queue);
            }
            if (track == null) {
                twice = false;
                track = open(hz, 384, false);
            }
            if (track == null)
                return;
            short[] block = new short[384], zeros = new short[twice ? 768 : 384];
            short[] wide = twice ? new short[768] : null;
            short last = 0;
            boolean sounding = false;
            long written = 0;
            boolean faded = false;
            int still = 0, cuts = 0;
            track.play();
            while (true) {
                // Al perder el foco o salir se entrega un último bloque que se apaga, sin cortar en seco.
                boolean running = active && audio == Thread.currentThread();
                if (!running && !sounding)
                    break;
                boolean audible = running && focused, fading = sounding && !audible;
                boolean rising = audible && !sounding;
                sounding = audible;
                // Sin foco, o sin efectos ni música que mezclar, tras un segundo se detiene la
                // salida: escribir silencio mantiene despierto el sonido de todo el teléfono.
                still = audible && !muted() ? 0 : still + 1;
                if (still > 64 && !fading) {
                    track.pause();
                    sounding = false;
                    asleep = true;
                    // Lo despiertan el dibujo, en cuanto hay algo que sonar, y el foco al volver. Si se
                    // pausa el juego lo interrumpe y el bucle termina en la siguiente vuelta. El plazo es
                    // solo una red de seguridad.
                    while (active && audio == Thread.currentThread() && !Thread.interrupted() &&
                           (!focused || strayed || muted())) {
                        if (focused && strayed) {
                            // Con la salida propia detenida, lo que suena es ajeno.
                            strayed = false;
                            yield(otherMusic());
                        } else
                            LockSupport.parkNanos(2000000000L);
                    }
                    asleep = false;
                    still = 0;
                    if (active && audio == Thread.currentThread())
                        track.play();
                    continue;
                }
                short[] out = zeros;
                if (audible || fading) {
                    pcm(block);
                    if (fading || rising)
                        fade(block, rising);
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
                    return;
                written += out.length;
                if (twice) {
                    final int now = track.getUnderrunCount();
                    // Si el sistema rehace la salida, como al cambiar de altavoz, vuelve a su búfer mayor.
                    if (now > cuts && queue < track.getBufferCapacityInFrames())
                        shorten(track, queue + 768);
                    else if (track.getBufferSizeInFrames() > queue)
                        shorten(track, queue);
                    cuts = now;
                }
                faded = fading;
            }
            // Lo último escrito aún no ha sonado: soltar la salida ya lo cortaría en seco.
            // La posición se lee antes de parar, que la pone a cero, y no cuenta toda la latencia.
            long left = written - (track.getPlaybackHeadPosition() & 0xffffffffL);
            track.stop();
            if (faded)
                SystemClock.sleep(Math.max(0, Math.min(80, 15 + left * 1000 / track.getSampleRate())));
        } catch (RuntimeException ex) {
            Log.w(TAG, "Sonido no disponible", ex);
        } finally {
            if (track != null)
                track.release();
        }
    }

    private static void fade(short[] block, boolean rising) {
        for (int i = 0; i < block.length; i++)
            block[i] = (short)(block[i] * (rising ? i : block.length - 1 - i) / block.length);
    }

    private final class Motor extends GLSurfaceView implements GLSurfaceView.Renderer {
        private volatile boolean animating = true;
        private volatile boolean screenOn;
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
            // El foco de los menús lo dibuja el motor: el resalte del sistema aclararía toda la imagen.
            if (Build.VERSION.SDK_INT >= 26)
                setDefaultFocusHighlightEnabled(false);
        }
        @Override
        public WindowInsets onApplyWindowInsets(WindowInsets insets) {
            if (Build.VERSION.SDK_INT >= 28) {
                DisplayCutout cut = insets.getDisplayCutout();
                left = cut == null ? 0 : cut.getSafeInsetLeft();
                right = cut == null ? 0 : cut.getSafeInsetRight();
                top = cut == null ? 0 : cut.getSafeInsetTop();
                bottom = cut == null ? 0 : cut.getSafeInsetBottom();
                // Al girar media vuelta el tamaño no cambia: la imagen quieta hay que pedirla.
                queueEvent(() -> {
                    layoutGame();
                    requestRender();
                });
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
            reserve();
        }
        // En carrera, deslizar el pulgar desde un mando junto al borde es conducir y no el gesto del
        // sistema que muestra las barras. En los menús los bordes vuelven a ser suyos.
        private void reserve() {
            if (Build.VERSION.SDK_INT < 29)
                return;
            final int w = getWidth(), h = getHeight();
            setSystemGestureExclusionRects(
                screenOn ? Arrays.asList(new Rect(0, h / 2, w / 4, h), new Rect(w - w / 4, h / 2, w, h))
                         : Collections.<Rect>emptyList());
        }
        private void layoutGame() {
            float sx = surfaceW / (float)Math.max(1, getWidth());
            float sy = surfaceH / (float)Math.max(1, getHeight());
            if (surfaceW > 0 && surfaceH > 0)
                size(surfaceW, surfaceH, Math.round(left * sx), Math.round(right * sx), Math.round(top * sy),
                     Math.round(bottom * sy));
        }
        private boolean ready, reported;
        private int shown;
        @Override
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            // Una superficie nueva no conserva el ritmo de dibujo pedido.
            requested = 0;
            final byte[] saved = load(prefs, "progreso");
            ready = init(saved, load(replays, "fantasmas"));
            // Vacío pese a existir la clave: ni siquiera se ha podido decodificar.
            final boolean lost = saved.length == 0 && prefs.contains("progreso");
            if (ready && (unreadable() || lost))
                keepCopy();
            if (!ready) {
                runOnUiThread(() -> {
                    uncover();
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
            if (asleep && !muted())
                LockSupport.unpark(audio);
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
            // Una imagen llega a la pantalla después de dibujarse. Empezar la cuarta quiere decir que
            // la primera ya se ha compuesto: entonces se destapa.
            if (ready && shown < 4) {
                if (++shown == 4)
                    runOnUiThread(Tony.this::uncover);
                else
                    requestRender();
            }
            final boolean moving = Tony.needsFrame();
            final boolean started = moving && !animating;
            final boolean changed = moving != animating;
            animating = moving;
            if (started)
                runOnUiThread(() -> {
                    // Lo que haya pasado en pausa no cuenta: seguir en plena llamada no vuelve a pausar.
                    callMode = audioMode();
                    follow();
                });
            if (changed)
                runOnUiThread(Tony.this::pace);
            // Fuera de la carrera rige el tiempo de espera de pantalla del sistema.
            final boolean on = Tony.awake();
            if (on != screenOn) {
                screenOn = on;
                runOnUiThread(() -> {
                    setKeepScreenOn(on);
                    reserve();
                });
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
            player = -1;
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                case MotionEvent.ACTION_POINTER_DOWN:
                    input(event, 0, index);
                    break;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_POINTER_UP:
                    // Un toque que el sistema anula, como el de la palma, se suelta sin pulsar nada.
                    input(event,
                          Build.VERSION.SDK_INT >= 33 && (event.getFlags() & MotionEvent.FLAG_CANCELED) != 0
                              ? 4
                              : 1,
                          index);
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
