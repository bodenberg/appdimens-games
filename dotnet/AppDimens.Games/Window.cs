// Reads the window of the game and follows it — the same as native/include/appdimens/window.h.
using System;

namespace AppDimens.Games
{
    /// <summary>What the library that opened the window says about it now.</summary>
    public struct WindowReading
    {
        /// <summary>The size of the picture in pixels (back buffer or framebuffer).</summary>
        public float WidthPx, HeightPx;
        /// <summary>The scale of the system: 1.5 is 150 %.</summary>
        public float ContentScale;
        /// <summary>Physical DPI of the monitor, 0 when unknown.</summary>
        public float Dpi;

        public WindowReading(float widthPx, float heightPx, float contentScale = 1f, float dpi = 0f)
        { WidthPx = widthPx; HeightPx = heightPx; ContentScale = contentScale; Dpi = dpi; }
    }

    /// <summary>
    /// Follows the window by itself. Say once where the size is, and call <see cref="Follow"/> in every frame: resize, full
    /// screen, rotation and a move to another monitor are seen without any event.
    /// <code>
    /// var window = new FollowedWindow(() =&gt; new WindowReading(GetRenderWidth(), GetRenderHeight()));
    /// if (window.Follow()) Relayout();   // in every frame
    /// float hud = 64f.ASdp();
    /// </code>
    /// </summary>
    public sealed class FollowedWindow
    {
        readonly Func<WindowReading> _read;
        readonly bool _publish;

        /// <summary>Settings of the game. They can change at any time and take effect in the next frame.</summary>
        public ScaleMode Mode = ScaleMode.Reference;
        /// <summary>Short side, in pixels, of the resolution that the sizes were designed for (Reference mode).</summary>
        public float ReferencePx = 1080f;
        public float FontScale = 1f;
        public bool MultiWindow;
        public UiMode UiMode = UiMode.Normal;

        /// <summary>The last state that was read.</summary>
        public WindowReading State { get; private set; }
        /// <summary>The sizes of the window: the reference window until the first <see cref="Follow"/>.</summary>
        public DimenMetrics Metrics { get; private set; }
        /// <summary>How many times something changed.</summary>
        public int Generation { get; private set; }

        /// <param name="read">Gives the size of the window now.</param>
        /// <param name="publish">Also feed <see cref="Live"/>, which <c>64f.ASdp()</c> reads. Turn it off for a second window.</param>
        public FollowedWindow(Func<WindowReading> read, bool publish = true)
        {
            if (read == null) throw new ArgumentNullException("read");
            _read = read; _publish = publish;
            Metrics = DimenMetrics.Reference;
        }

        /// <summary>Reads the window. True when something changed, and in the first call. A minimized window changes nothing.</summary>
        public bool Follow()
        {
            WindowReading now = _read();
            if (!(now.WidthPx > 0 && now.HeightPx > 0)) return false;
            if (!(now.ContentScale > 0)) now.ContentScale = 1f;
            if (!(now.Dpi > 0)) now.Dpi = 0f;
            State = now;
            float param = Mode == ScaleMode.Content ? now.ContentScale
                : Mode == ScaleMode.Dpi ? (now.Dpi > 0 ? now.Dpi : 160f * now.ContentScale) : ReferencePx;
            var surface = new Surface(now.WidthPx, now.HeightPx, Mode, param) { Dpi = now.Dpi, FontScale = FontScale, MultiWindow = MultiWindow, UiMode = UiMode };
            DimenInput input = surface.ToInput();
            if (_publish) Live.Publish(input);
            var next = new DimenMetrics(input, (uint)(Generation + 1));
            if (Generation > 0 && Metrics.SameInputs(next)) return false;
            Metrics = next;
            Generation++;
            return true;
        }
    }
}
