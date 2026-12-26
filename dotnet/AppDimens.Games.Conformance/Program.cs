// Answers the AppDimens conformance kit with the public API of the C# sources:
//   python3 <hub>/conformance/run.py -- dotnet run --project dotnet/AppDimens.Games.Conformance -c Release --
// <hub> is a checkout of https://github.com/bodenberg/appdimens; add -p:Unity=true for the Unity package.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text.Json;
using AppDimens;
using AppDimens.Games;
using AppDimensGames.Custom;

static class Program
{
    static readonly string[] Prefixes = { "", "a", "p", "pw", "f", "i", "log", "dg", "pr", "ft", "fl", "d" };
    static readonly Dictionary<string, MethodInfo> TokenMethods = typeof(Tokens).GetMethods()
        .Where(m => m.IsStatic && m.GetParameters()[0].ParameterType == typeof(float)).ToDictionary(m => m.Name);
    static readonly Dictionary<string, IReadOnlyDictionary<string, ScalingStrategy>> Documents = new Dictionary<string, IReadOnlyDictionary<string, ScalingStrategy>>();

    static double D(JsonElement e, string name) => e.GetProperty(name).GetDouble();
    static float F(JsonElement e, string name) => (float)D(e, name);
    static bool B(JsonElement e, string name) => e.GetProperty(name).GetBoolean();
    static string S(JsonElement e, string name) => e.GetProperty(name).GetString();
    static T Enumerate<T>(JsonElement e, string name) where T : struct => Enum.Parse<T>(S(e, name).Replace("_", ""), true);

    static Dictionary<string, object> Value(double v) =>
        double.IsFinite(v) ? new Dictionary<string, object> { ["value"] = v } : new Dictionary<string, object> { ["nonFinite"] = true };

    static DimenInput Input(JsonElement s) => new DimenInput(D(s, "width"), D(s, "height"), D(s, "density"), D(s, "fontScale"))
    {
        SmallestWidth = D(s, "smallestWidth"), MultiWindow = B(s, "multiWindow"),
        Orientation = B(s, "landscape") ? Orientation.Landscape : Orientation.Portrait,
    };

    static ScreenSnapshot Snapshot(JsonElement s) => new ScreenSnapshot(F(s, "width"), F(s, "height"), F(s, "smallestWidth"), F(s, "density"),
        F(s, "fontScale"), B(s, "landscape"), B(s, "multiWindow"), Enumerate<AppDimensGames.Custom.DeviceClass>(s, "device"));

    /// <summary>Kotlin spelling → C#: pwhdpLwia → PWHdpLwia.</summary>
    static string CSharpName(string name, string strategy)
    {
        var p = Prefixes[(int)Enum.Parse<Strategy>(strategy, true)];
        return p.ToUpperInvariant() + char.ToUpperInvariant(name[p.Length]) + name.Substring(p.Length + 1);
    }

    static Dictionary<string, object> Answer(string op, JsonElement c)
    {
        var m = c.TryGetProperty("screen", out var screen) ? new DimenMetrics(Input(screen)) : null;
        switch (op)
        {
            case "factor":
            {
                var (s, q, inv, ignore, ar) = (Enumerate<Strategy>(c, "strategy"), Enumerate<Qualifier>(c, "qualifier"),
                    Enumerate<Inverter>(c, "inverter"), B(c, "ignoreMultiWindow"), B(c, "aspectRatio"));
                var k = c.GetProperty("sensitivity");
                if (k.ValueKind != JsonValueKind.Null) return Value(m.ComputeFactor(s, q, inv, ignore, ar, k.GetDouble()));
                // The precomputed table where the pair (axis, inverter) has a slot: it is what every token reads.
                for (var v = Variant.S; v <= Variant.WPh; v++)
                    if (VariantAxis[(int)v] == (q, inv)) return Value(m.Factor(s, Constants.Slot(v, ar, ignore)));
                return Value(m.ComputeFactor(s, q, inv, ignore, ar));
            }
            case "name":
            {
                float value = F(c, "base");
                if (!Token.TryParse(S(c, "name"), out var token)) return new Dictionary<string, object> { ["unsupported"] = "token " + S(c, "name") };
                float resolved = m.Resolve(token, value);
                if (TokenMethods.TryGetValue(CSharpName(S(c, "name"), S(c, "strategy")), out var method)) // 64f.HdpLw() reads the live snapshot
                {
                    Live.Publish(Input(screen));
                    float extension = (float)method.Invoke(null, new object[] { value });
                    if (extension != resolved) throw new InvalidOperationException($"{method.Name}: extension {extension}, token {resolved}");
                }
                return Value(resolved);
            }
            case "size":
                return Value(m.Resolve(new Token { Strategy = Enumerate<Strategy>(c, "strategy"), Kind = Enumerate<Kind>(c, "kind"), Px = B(c, "px") }, F(c, "base")));
            case "space":
            {
                float p = F(c, "percent");
                return Value(S(c, "axis") == "WIDTH" ? m.SpaceW(p) : S(c, "axis") == "HEIGHT" ? m.SpaceH(p) : m.SpaceSw(p));
            }
            case "unit":
                return Value(Physical(c, S(c, "to")));
            case "radius":
            {
                float v = S(c, "unit") == "dp" ? F(c, "value") : Physical(c, "dp");
                return Value(S(c, "from") == "diameter" ? DimenMetrics.RadiusFromDiameter(v) : DimenMetrics.RadiusFromCircumference(v));
            }
            case "resize":
            {
                float limit = F(c, "limit");
                new ResizeRange(F(c, "min"), F(c, "max"), F(c, "step")).TryFit(x => x <= limit, out var best);
                return Value(best);
            }
            case "resizeSteps":
            {
                var r = new ResizeRange(F(c, "min"), F(c, "max"), F(c, "step"));
                return new Dictionary<string, object> { ["count"] = r.Count, ["first"] = r[0], ["last"] = r[r.Count - 1] };
            }
            case "expression":
            {
                ScalingStrategy strategy;
                try { strategy = ScalingStrategies.Formula(S(c, "formula")); }
                catch (Exception e) when (e is ArgumentException || e is FormatException) { return new Dictionary<string, object> { ["error"] = true }; }
                return Value(strategy.Resolve(Snapshot(screen)).Scale(F(c, "base")));
            }
            case "document":
                ScalingStrategies.ResetForTesting();
                try { ScalingStrategies.LoadJson(S(c, "document")); return new Dictionary<string, object> { ["accepted"] = true }; }
                catch (Exception e) when (e is ArgumentException || e is FormatException || e is KeyNotFoundException)
                { return new Dictionary<string, object> { ["accepted"] = false }; }
            case "custom":
            {
                var text = S(c, "document");
                if (!Documents.TryGetValue(text, out var loaded))
                {
                    ScalingStrategies.ResetForTesting();
                    Documents[text] = loaded = ScalingStrategies.LoadJson(text);
                }
                var r = loaded[S(c, "strategy")].Resolve(Snapshot(screen));
                float value = F(c, "base");
                return new Dictionary<string, object> { ["factor"] = r.Factor, ["dp"] = r.Scale(value), ["spDp"] = r.ScaleSpDp(value), ["rules"] = r.AppliedRules };
            }
            default:
                return new Dictionary<string, object> { ["unsupported"] = op };
        }
    }

    static readonly (Qualifier, Inverter)[] VariantAxis =
    {
        (Qualifier.SmallWidth, Inverter.Default), (Qualifier.Height, Inverter.Default), (Qualifier.Width, Inverter.Default),
        (Qualifier.SmallWidth, Inverter.SwToPh), (Qualifier.SmallWidth, Inverter.SwToLh), (Qualifier.SmallWidth, Inverter.SwToPw),
        (Qualifier.SmallWidth, Inverter.SwToLw), (Qualifier.Height, Inverter.PhToLw), (Qualifier.Height, Inverter.LhToPw),
        (Qualifier.Width, Inverter.PwToLh), (Qualifier.Width, Inverter.LwToPh),
    };

    static float Physical(JsonElement c, string to)
    {
        var m = new DimenMetrics(new DimenInput(300, 533, D(c, "density"), D(c, "fontScale")) { Dpi = D(c, "ppi") });
        float v = F(c, "value");
        switch (S(c, "unit") + " " + to)
        {
            case "mm dp": return m.Mm(v);
            case "mm px": return m.MmPx(v);
            case "mm sp": return m.MmSp(v);
            case "cm dp": return m.Cm(v);
            case "cm px": return m.CmPx(v);
            case "cm sp": return m.CmSp(v);
            case "inch dp": return m.Inch(v);
            case "inch px": return m.InchPx(v);
            default: return m.InchSp(v);
        }
    }

    static void Main(string[] args)
    {
        using var output = new StreamWriter(args[1]);
        foreach (var line in File.ReadLines(args[0]))
        {
            using var request = JsonDocument.Parse(line);
            var answer = Answer(S(request.RootElement, "op"), request.RootElement.GetProperty("in"));
            answer["id"] = S(request.RootElement, "id");
            output.WriteLine(JsonSerializer.Serialize(answer));
        }
    }
}
