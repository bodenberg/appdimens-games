using System.Numerics;
using System.Runtime.InteropServices;
using AppDimens.Games;
using Raylib_cs;
using static Raylib_cs.Raylib;
using Rectangle = Raylib_cs.Rectangle;

namespace Showcase;

enum Mode { Native, Fsr1, Sgsr1, Supersample }

/// <summary>
/// A 3D scene drawn at a lower (or higher) resolution than the window, then resized by the shaders of the package. The
/// governor turns the GPU time into a render scale. This is the part to copy into a raylib game; with MonoGame, Stride or
/// your own renderer use the same <see cref="GameShaders"/> sources and <see cref="ShaderParameters"/> values.
/// </summary>
sealed class Scene : IDisposable
{
    const float Supersampling = 1.5f, Sharpness = 0.3f;

    // raylib draws textured quads with these attributes. The shaders of the package take the texture position as vUV.
    const string Vertex = """
        #version 330 core
        in vec3 vertexPosition;
        in vec2 vertexTexCoord;
        uniform mat4 mvp;
        out vec2 vUV;
        void main() { vUV = vertexTexCoord; gl_Position = mvp * vec4(vertexPosition, 1.0); }
        """;

    readonly Shader _easu = Load(GameShaders.Fsr1Easu), _rcas = Load(GameShaders.Fsr1Rcas), _sgsr = Load(GameShaders.Sgsr1), _downscale = Load(GameShaders.Downscale);
    readonly GpuTimer _timer = new();
    readonly float _refreshHz;
    RenderTexture2D _color, _upscaled, _output;
    FrameGovernor _governor;
    Mode _mode;
    float _time;

    public string Status { get; private set; } = "";
    public Vector2 RenderSize { get; private set; }
    public float GpuMilliseconds => _timer.Milliseconds;

    public Scene(float refreshHz)
    {
        _refreshHz = refreshHz > 0 ? refreshHz : 60;
        _governor = new FrameGovernor(_refreshHz, _refreshHz);
    }

    static Shader Load(string fragment)
    {
        var shader = LoadShaderFromMemory(Vertex, "#version 330 core\n" + fragment);
        // raylib falls back to its own shader when one does not compile; that one has no uParam.
        if (GetShaderLocation(shader, "uParam") < 0) throw new InvalidOperationException("A shader did not compile; the log above says why.");
        return shader;
    }

    /// <summary>Draws the scene and returns the finished image, as large as the window. Call it outside of BeginDrawing.</summary>
    public Texture2D Render(Mode mode, UpscaleQuality quality, bool governed, int width, int height, float seconds)
    {
        if (mode != _mode) { _governor = new FrameGovernor(_refreshHz, _refreshHz); _mode = mode; }
        _time += MathF.Min(seconds, 0.1f);
        if (_timer.TryRead(out var gpuMs) && governed) _governor.Update(gpuMs);

        var upscaler = mode == Mode.Fsr1 ? Upscaler.Fsr1 : mode == Mode.Sgsr1 ? Upscaler.Sgsr : Upscaler.None;
        var size = mode == Mode.Supersample
            ? Upscaling.Supersample(width, height, Supersampling, 8192)
            : Upscaling.ForScale(width, height, (governed ? _governor.Scale : 1) / Upscaling.Ratio(upscaler, quality));
        RenderSize = new Vector2(size.Width, size.Height);

        // The texture keeps its largest size and the scene uses a corner of it: the governor changes the scale all the time,
        // and creating textures in the middle of a game makes it stutter.
        Resize(ref _color, Math.Max(size.Width, width), Math.Max(size.Height, height));
        Resize(ref _upscaled, width, height);
        Resize(ref _output, width, height);

        _timer.Begin();
        BeginTextureMode(_color);
        ClearBackground(new Color(107, 158, 209, 255));
        BeginMode3D(new Camera3D(new Vector3(13 * MathF.Cos(_time * 0.2f), 6, 13 * MathF.Sin(_time * 0.2f)), new Vector3(0, 1.2f, 0), Vector3.UnitY, 50, CameraProjection.Perspective));
        // raylib takes the aspect ratio from the texture; use the one of the window.
        Rlgl.SetMatrixProjection(ToRaylib(Gfx.Perspective(GraphicsApi.OpenGL, 50 * Fov.Deg2Rad, (float)width / height, 0.1f, 100)));
        Rlgl.Viewport(0, 0, size.Width, size.Height);
        DrawScene();
        EndMode3D();
        EndTextureMode();

        if (mode == Mode.Supersample) Pass(_downscale, _color.Texture, _output, ShaderParameters.Spatial(size.Width, size.Height, _color.Texture.Width, _color.Texture.Height, width, height));
        else
        {
            Pass(mode == Mode.Fsr1 ? _easu : _sgsr, _color.Texture, _upscaled, ShaderParameters.Spatial(size.Width, size.Height, _color.Texture.Width, _color.Texture.Height, width, height));
            Pass(_rcas, _upscaled.Texture, _output, ShaderParameters.Sharpen(width, height, Sharpness));
        }
        _timer.End();

        // Generated frames need motion vectors: see native/examples/showcase. The plan is the same in every language.
        var plan = FramePlan.Create(_refreshHz / 2, _refreshHz, FramePlan.MaxMultiplier(FrameGenerator.BuiltIn));
        Status = $"{size.Width} x {size.Height} -> {width} x {height}\nGPU {_timer.Milliseconds:0.0} ms, scale {_governor.Scale:0.00}, mip bias {Upscaling.MipBias(upscaler, size.Width, width):0.00}\n"
            + (plan.Multiplier > 1 ? $"frame generation at {_refreshHz:0} Hz: render {plan.RenderFps:0}, show {plan.DisplayFps:0} (+{plan.AddedLatencyMs:0.0} ms)" : $"frame generation at {_refreshHz:0} Hz: off, the base rate would be too low");
        return _output.Texture;
    }

    void DrawScene()
    {
        DrawPlane(Vector3.Zero, new Vector2(60, 60), new Color(70, 92, 74, 255));
        for (var i = -15; i <= 15; i++) // thin lines show what an upscaler does
        {
            DrawLine3D(new Vector3(i, 0.01f, -15), new Vector3(i, 0.01f, 15), new Color(190, 200, 190, 255));
            DrawLine3D(new Vector3(-15, 0.01f, i), new Vector3(15, 0.01f, i), new Color(190, 200, 190, 255));
        }
        for (var i = 0; i < 49; i++)
        {
            float x = i % 7 - 3, z = i / 7 - 3, h = 1 + 0.6f * MathF.Sin(_time * 1.5f + i);
            var at = new Vector3(x * 1.7f, h, z * 1.7f);
            DrawCubeV(at, new Vector3(0.9f, h * 2, 0.9f), ColorFromHSV(i * 7.3f, 0.65f, 0.9f));
            DrawCubeWiresV(at, new Vector3(0.9f, h * 2, 0.9f), Color.Black);
        }
    }

    static void Pass(Shader shader, Texture2D from, RenderTexture2D to, float[] parameters)
    {
        BeginTextureMode(to);
        BeginShaderMode(shader);
        SetShaderValueV(shader, GetShaderLocation(shader, "uParam"), parameters, ShaderUniformDataType.Vec4, 8);
        // Negative height: OpenGL render textures start at the bottom.
        DrawTexturePro(from, new Rectangle(0, 0, from.Width, -from.Height), new Rectangle(0, 0, to.Texture.Width, to.Texture.Height), Vector2.Zero, 0, Color.White);
        EndShaderMode();
        EndTextureMode();
    }

    static void Resize(ref RenderTexture2D target, int width, int height)
    {
        if (target.Texture.Width == width && target.Texture.Height == height) return;
        if (target.Id != 0) UnloadRenderTexture(target);
        target = LoadRenderTexture(width, height);
        SetTextureFilter(target.Texture, TextureFilter.Bilinear);
        SetTextureWrap(target.Texture, TextureWrap.Clamp);
    }

    // The package returns column-major arrays. Raylib-cs stores a matrix transposed in System.Numerics.
    static Matrix4x4 ToRaylib(float[] m) => new(m[0], m[4], m[8], m[12], m[1], m[5], m[9], m[13], m[2], m[6], m[10], m[14], m[3], m[7], m[11], m[15]);

    public void Dispose()
    {
        foreach (var s in new[] { _easu, _rcas, _sgsr, _downscale }) UnloadShader(s);
        foreach (var t in new[] { _color, _upscaled, _output }) if (t.Id != 0) UnloadRenderTexture(t);
        _timer.Dispose();
    }
}

/// <summary>Time that the GPU needs, read a few frames later so that the CPU never waits for it. raylib has no function for this.</summary>
sealed unsafe class GpuTimer : IDisposable
{
    const uint TimeElapsed = 0x88BF, Result = 0x8866, Available = 0x8867;
    readonly delegate* unmanaged<int, uint*, void> _generate = (delegate* unmanaged<int, uint*, void>)Function("glGenQueries");
    readonly delegate* unmanaged<int, uint*, void> _delete = (delegate* unmanaged<int, uint*, void>)Function("glDeleteQueries");
    readonly delegate* unmanaged<uint, uint, void> _begin = (delegate* unmanaged<uint, uint, void>)Function("glBeginQuery");
    readonly delegate* unmanaged<uint, void> _end = (delegate* unmanaged<uint, void>)Function("glEndQuery");
    readonly delegate* unmanaged<uint, uint, int*, void> _int = (delegate* unmanaged<uint, uint, int*, void>)Function("glGetQueryObjectiv");
    readonly delegate* unmanaged<uint, uint, ulong*, void> _ulong = (delegate* unmanaged<uint, uint, ulong*, void>)Function("glGetQueryObjectui64v");
    uint _query;
    bool _measuring, _waiting;

    public float Milliseconds { get; private set; }

    public GpuTimer() { fixed (uint* q = &_query) _generate(1, q); }

    static void* Function(string name)
    {
        var text = Marshal.StringToCoTaskMemUTF8(name);
        try
        {
            var function = (void*)Rlgl.GetProcAddress((sbyte*)text);
            return function != null ? function : throw new EntryPointNotFoundException(name);
        }
        finally { Marshal.FreeCoTaskMem(text); }
    }

    public void Begin() { if (_waiting) return; Rlgl.DrawRenderBatchActive(); _begin(TimeElapsed, _query); _measuring = true; }
    public void End() { if (!_measuring) return; Rlgl.DrawRenderBatchActive(); _end(TimeElapsed); _measuring = false; _waiting = true; }

    public bool TryRead(out float milliseconds)
    {
        int ready = 0;
        if (_waiting) _int(_query, Available, &ready);
        if (ready != 0)
        {
            ulong ns;
            _ulong(_query, Result, &ns);
            Milliseconds = ns / 1e6f;
            _waiting = false;
        }
        milliseconds = Milliseconds;
        return ready != 0;
    }

    public void Dispose() { fixed (uint* q = &_query) _delete(1, q); }
}
