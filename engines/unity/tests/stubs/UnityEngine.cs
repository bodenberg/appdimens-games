// Minimal UnityEngine API surface used by the package — compile-check only (CI without Unity).
#pragma warning disable CS0067, CS1591
using System;
namespace UnityEngine
{
    public enum ScaleMode { StretchToFill, ScaleAndCrop, ScaleToFit } // real Unity type: checks name resolution
    public class Object { public static void DontDestroyOnLoad(Object o) { } public static void Destroy(Object o) { } public static bool operator ==(Object a, Object b) => ReferenceEquals(a, b); public static bool operator !=(Object a, Object b) => !ReferenceEquals(a, b); public override bool Equals(object o) => ReferenceEquals(this, o); public override int GetHashCode() => 0; }
    public class Component : Object { public Transform transform => null; public GameObject gameObject => null; public T GetComponent<T>() => default(T); }
    public class Transform : Component { public Vector3 position, localPosition, localScale; public Quaternion rotation; public void SetParent(Transform p) { } public void LookAt(Vector3 at) { } }
    public sealed class RectTransform : Transform { public Vector2 anchorMin, anchorMax; }
    public class Behaviour : Component { public bool enabled; }
    public class MonoBehaviour : Behaviour { }
    public sealed class GameObject : Object { public GameObject(string n) { } public T AddComponent<T>() where T : Component => default(T); public T GetComponent<T>() => default(T); public Transform transform => null; public void SetActive(bool a) { } public static GameObject CreatePrimitive(PrimitiveType t) => null; }
    public enum PrimitiveType { Sphere, Capsule, Cylinder, Cube, Plane, Quad }
    public struct Vector2 { public float x, y; public Vector2(float x, float y) { this.x = x; this.y = y; } }
    public struct Vector3 { public float x, y, z; public Vector3(float x, float y, float z) { this.x = x; this.y = y; this.z = z; } public static Vector3 zero => default(Vector3); public static Vector3 one => new Vector3(1, 1, 1); }
    public struct Quaternion { public static Quaternion Euler(float x, float y, float z) => default(Quaternion); }
    public struct Color { public float r, g, b, a; public Color(float r, float g, float b) { this.r = r; this.g = g; this.b = b; a = 1; } public Color(float r, float g, float b, float a) { this.r = r; this.g = g; this.b = b; this.a = a; } public static Color white => default(Color); public static Color black => default(Color); public static Color HSVToRGB(float h, float s, float v) => default(Color); }
    public enum FilterMode { Point, Bilinear, Trilinear }
    public class Texture : Object { public int width, height; public FilterMode filterMode; }
    public sealed class Texture2D : Texture { public static Texture2D whiteTexture => null; public static Texture2D blackTexture => null; }
    public class RenderTexture : Texture { public RenderTexture(int w, int h, int depth) { } public void Release() { } }
    public class Material : Object { public Color color; }
    public class Renderer : Component { public Material material; }
    public enum LightType { Spot, Directional, Point }
    public sealed class Light : Behaviour { public LightType type; }
    public enum CameraClearFlags { Skybox = 1, SolidColor = 2 }
    public class TextAsset : Object { public string text => ""; }
    public static class Resources { public static T Load<T>(string path) where T : Object => null; }
    public enum TextClipping { Overflow, Clip }
    public class GUIContent { public static GUIContent none; public GUIContent(string text) { } }
    public class GUIStyleState { public Color textColor; }
    public class GUIStyle { public static GUIStyle none => null; public GUIStyle(GUIStyle o) { } public bool wordWrap, richText; public TextClipping clipping; public int fontSize; public GUIStyleState normal; public Vector2 CalcSize(GUIContent c) => default(Vector2); }
    public class GUISkin : Object { public GUIStyle label; }
    public static class GUI { public static Color color; public static GUISkin skin; public static void DrawTexture(Rect r, Texture t) { } public static void Label(Rect r, string s, GUIStyle g) { } public static bool Button(Rect r, GUIContent c, GUIStyle g) => false; }
    public struct Rect : IEquatable<Rect>
    {
        public float x, y, width, height;
        public Rect(float x, float y, float width, float height) { this.x = x; this.y = y; this.width = width; this.height = height; }
        public bool Equals(Rect o) => x == o.x && y == o.y && width == o.width && height == o.height;
        public override bool Equals(object o) => o is Rect r && Equals(r);
        public override int GetHashCode() => 0;
        public static bool operator ==(Rect a, Rect b) => a.Equals(b);
        public static bool operator !=(Rect a, Rect b) => !a.Equals(b);
    }
    public struct RefreshRate { public double value => 60; }
    public struct Resolution { public int width, height, refreshRate; public RefreshRate refreshRateRatio => default(RefreshRate); }
    public static class Screen { public static Resolution currentResolution => default(Resolution); public static int width, height; public static float dpi; public static Rect safeArea; public static bool fullScreen; }
    public static class Mathf { public static float Max(float a, float b) => Math.Max(a, b); public static int Max(int a, int b) => Math.Max(a, b); public static float Min(float a, float b) => Math.Min(a, b); public static float Clamp(float v, float a, float b) => Math.Max(a, Math.Min(b, v)); public static float Sin(float v) => (float)Math.Sin(v); public static float Cos(float v) => (float)Math.Cos(v); public static int RoundToInt(float v) => (int)Math.Round(v); public static float Round(float f) => (float)Math.Round(f); }
    public sealed class Canvas : Behaviour { public float scaleFactor; }
    public sealed class Camera : Behaviour { public float aspect, fieldOfView, orthographicSize; public bool orthographic, allowDynamicResolution, useJitteredProjectionMatrixForTransparentRendering; public RenderTexture targetTexture; public CameraClearFlags clearFlags; public Color backgroundColor; public Matrix4x4 projectionMatrix, nonJitteredProjectionMatrix; public void ResetProjectionMatrix() { } }
    public struct Matrix4x4 { float _v; public float this[int row, int column] { get => _v; set => _v = value; } }
    public static class Time { public static float realtimeSinceStartup, time, deltaTime; }
    public static class QualitySettings { public static int vSyncCount; }
    public enum RuntimePlatform { WebGLPlayer = 17 }
    public static class Application { public static int targetFrameRate; public static RuntimePlatform platform => default(RuntimePlatform); }
    public class AndroidJavaException : Exception { }
    public class AndroidJavaObject : IDisposable { public T Call<T>(string m, params object[] a) => default(T); public T GetStatic<T>(string f) => default(T); public void Dispose() { } }
    public class AndroidJavaClass : AndroidJavaObject { public AndroidJavaClass(string n) { } }
    public struct FrameTiming { public double gpuFrameTime, cpuFrameTime; }
    public static class FrameTimingManager { public static void CaptureFrameTimings() { } public static uint GetLatestTimings(uint n, FrameTiming[] t) => 0; }
    public static class ScalableBufferManager { public static void ResizeBuffers(float w, float h) { } }
    public static class Debug { public static void Log(object o) { } }
    public enum DeviceType { Unknown, Handheld, Console, Desktop }
    public static class SystemInfo { public static DeviceType deviceType => DeviceType.Unknown; public static int graphicsDeviceVendorID => 0; public static string graphicsDeviceName => ""; public static string graphicsDeviceVendor => ""; public static UnityEngine.Rendering.GraphicsDeviceType graphicsDeviceType => default(UnityEngine.Rendering.GraphicsDeviceType); }
    public enum RuntimeInitializeLoadType { AfterSceneLoad, BeforeSceneLoad }
    public sealed class RuntimeInitializeOnLoadMethodAttribute : Attribute { public RuntimeInitializeOnLoadMethodAttribute(RuntimeInitializeLoadType t) { } }
    public sealed class DefaultExecutionOrderAttribute : Attribute { public DefaultExecutionOrderAttribute(int o) { } }
    public sealed class DisallowMultipleComponentAttribute : Attribute { }
    public sealed class ExecuteAlwaysAttribute : Attribute { }
    public sealed class RequireComponentAttribute : Attribute { public RequireComponentAttribute(Type t) { } }
    public sealed class AddComponentMenuAttribute : Attribute { public AddComponentMenuAttribute(string m) { } }
    public sealed class TooltipAttribute : Attribute { public TooltipAttribute(string t) { } }
    public sealed class HeaderAttribute : Attribute { public HeaderAttribute(string t) { } }
    public sealed class RangeAttribute : Attribute { public RangeAttribute(float a, float b) { } }
}
namespace UnityEngine.Rendering
{
    public enum GraphicsDeviceType { Direct3D11 = 2, OpenGLES3 = 11, Metal = 16, OpenGLCore = 17, Direct3D12 = 18, Vulkan = 21 }
    public class RenderPipelineAsset : UnityEngine.Object { }
    public static class GraphicsSettings { public static RenderPipelineAsset currentRenderPipeline; }
}
namespace UnityEditor
{
    public sealed class InitializeOnLoadAttribute : Attribute { }
    public static class PlayerSettings { public static bool enableFrameTimingStats; }
}
