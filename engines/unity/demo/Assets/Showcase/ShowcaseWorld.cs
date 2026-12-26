using AppDimens.Games;
using AppDimens.Games.Unity;
using UnityEngine;

/// <summary>
/// A 3D scene drawn at the render scale of a preset, which the governor lowers while the GPU is late or the phone is hot.
/// With URP or HDRP let the pipeline scale and upscale (FSR, STP, DLSS): AppDimensUpscaling.ApplyToPipeline sets the scale.
/// </summary>
public sealed class ShowcaseWorld : MonoBehaviour
{
    Camera _camera;
    Transform _root;
    Transform[] _towers;
    FrameGovernor _governor;
    UpscaleQuality _quality;
    RenderTexture _image;
    readonly FrameTiming[] _timings = new FrameTiming[1];

    public string Status { get; private set; } = "";
    public Texture Image { get { return _image != null ? (Texture)_image : Texture2D.blackTexture; } }

    public void Show(bool visible, UpscaleQuality quality, bool governed)
    {
        if (_root == null) { if (!visible) return; Build(); }
        _root.gameObject.SetActive(visible);
        if (!visible) return;

        float refresh = AppDimensUpscaling.RefreshRate(), preset = AppDimensUpscaling.RenderScale(Upscaler.Fsr1, quality);
        if (_governor == null || quality != _quality) { _governor = new FrameGovernor(refresh, refresh, 30f, Mathf.Min(0.5f, preset), preset); _quality = quality; }
        FrameTimingManager.CaptureFrameTimings();
        float gpu = FrameTimingManager.GetLatestTimings(1, _timings) > 0 ? (float)_timings[0].gpuFrameTime : 0f;
        RenderSize size = Upscaling.ForScale(Screen.width, Screen.height, governed ? _governor.Update(gpu) : preset);
        if (_image == null || _image.width != size.Width || _image.height != size.Height)
        {
            if (_image != null) { _camera.targetTexture = null; _image.Release(); Destroy(_image); }
            _image = new RenderTexture(size.Width, size.Height, 24) { filterMode = FilterMode.Bilinear };
            _camera.targetTexture = _image;
        }

        float t = Time.time;
        for (int i = 0; i < _towers.Length; i++)
        {
            float h = 2f + 1.2f * Mathf.Sin(t * 1.5f + i);
            _towers[i].localScale = new Vector3(0.9f, h, 0.9f);
            _towers[i].localPosition = new Vector3((i % 7 - 3) * 1.7f, h / 2f, (i / 7 - 3) * 1.7f);
        }
        _camera.transform.position = new Vector3(13f * Mathf.Cos(t * 0.2f), 6f, 13f * Mathf.Sin(t * 0.2f));
        _camera.transform.LookAt(new Vector3(0f, 1.2f, 0f));

        // What this project can use. Add the bits of DLSS, FSR 3/4 or XeSS once their package says that they work here.
        GraphicsDevice device = AppDimensUpscaling.Device(GraphicsPicker.Bit(Upscaler.Fsr1) | GraphicsPicker.Bit(Upscaler.Sgsr), 0, false);
        FramePlan plan = FramePlan.Create(refresh / 2f, refresh, 2);
        Status = SystemInfo.graphicsDeviceName + ", best here: " + GraphicsPicker.PickUpscaler(device)
            + "\n" + size.Width + " x " + size.Height + " -> " + Screen.width + " x " + Screen.height
            + "\nGPU " + gpu.ToString("0.0") + " ms, scale " + _governor.Scale.ToString("0.00") + " at " + _governor.Fps.ToString("0") + " fps"
            + "\nframe generation plan: x" + plan.Multiplier;
    }

    void Build()
    {
        _root = new GameObject("World").transform;
        _camera = new GameObject("Camera").AddComponent<Camera>();
        _camera.transform.SetParent(_root);
        _camera.clearFlags = CameraClearFlags.SolidColor;
        _camera.backgroundColor = new Color(0.42f, 0.62f, 0.82f);
        // 50 degrees at 16:9; a tall window keeps the width of the view instead.
        AppDimensCamera fov = _camera.gameObject.AddComponent<AppDimensCamera>();
        fov.designVerticalFov = 50f;
        fov.Apply();
        Light sun = new GameObject("Sun").AddComponent<Light>();
        sun.type = LightType.Directional;
        sun.transform.SetParent(_root);
        sun.transform.rotation = Quaternion.Euler(50f, 30f, 0f);
        Box(new Vector3(0f, -0.05f, 0f), new Vector3(60f, 0.1f, 60f), new Color(0.27f, 0.36f, 0.29f));
        for (int i = -15; i <= 15; i++) // thin lines show what an upscaler does
        {
            Box(new Vector3(i, 0f, 0f), new Vector3(0.03f, 0.02f, 30f), new Color(0.75f, 0.8f, 0.75f));
            Box(new Vector3(0f, 0f, i), new Vector3(30f, 0.02f, 0.03f), new Color(0.75f, 0.8f, 0.75f));
        }
        _towers = new Transform[49];
        for (int i = 0; i < _towers.Length; i++) _towers[i] = Box(Vector3.zero, Vector3.one, Color.HSVToRGB(i / 49f, 0.65f, 0.9f));
    }

    Transform Box(Vector3 at, Vector3 size, Color color)
    {
        GameObject box = GameObject.CreatePrimitive(PrimitiveType.Cube);
        box.transform.SetParent(_root);
        box.transform.localPosition = at;
        box.transform.localScale = size;
        box.GetComponent<Renderer>().material.color = color;
        return box.transform;
    }

    void OnDestroy() { if (_image != null) { _image.Release(); Destroy(_image); } if (_root != null) Destroy(_root.gameObject); }
}
