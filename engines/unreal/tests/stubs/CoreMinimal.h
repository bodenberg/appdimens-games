// Minimal UE5 API surface for compile-checking the AppDimens plugin (not the engine).
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <initializer_list>
typedef int32_t int32; typedef uint32_t uint32; typedef uint8_t uint8; typedef char16_t TCHAR;
#define TEXT(x) u##x
#define UCLASS(...)
#define UENUM(...)
#define USTRUCT(...)
#define PLATFORM_ANDROID 0
#define PLATFORM_IOS 0
#define UFUNCTION(...)
#define UPROPERTY(...)
#define GENERATED_BODY()
#define THIRD_PARTY_INCLUDES_START
#define THIRD_PARTY_INCLUDES_END
#define APPDIMENS_API
struct FIntPoint { int32 X = 0, Y = 0; FIntPoint() {} FIntPoint(int32 x, int32 y) : X(x), Y(y) {} };
struct FMath {
  template <class T> static T Max(T a, T b) { return a > b ? a : b; }
  template <class T> static T Min(T a, T b) { return a < b ? a : b; }
  template <class T> static T Clamp(T v, T lo, T hi) { return Max(lo, Min(hi, v)); }
  static float Sin(float v) { return std::sin(v); } static double Sin(double v) { return std::sin(v); }
  static float Cos(float v) { return std::cos(v); } static double Cos(double v) { return std::cos(v); }
  static int32 RoundToInt(float v) { return (int32)std::floor(v + .5f); }
};
// Printf keeps the format text only: enough to compile and to measure something.
class FString {
  std::u16string s;
public:
  FString() {} FString(const TCHAR* t) : s(t) {}
  const TCHAR* operator*() const { return s.c_str(); }
  int32 Len() const { return (int32)s.size(); }
  bool operator==(const TCHAR* t) const { return s == t; }
  bool operator!=(const TCHAR* t) const { return s != t; }
  FString operator/(const TCHAR* t) const { FString r; r.s = s + u"/" + t; return r; }
  void Append(char c) { s.push_back((TCHAR)(unsigned char)c); }
  template <int32 N, class... A> static FString Printf(const TCHAR (&f)[N], A...) { static_assert((!std::is_class_v<A> && ...), "pass *String to Printf"); return FString(f); }
};
class FName { FString s; public: FName() {} FName(const TCHAR* t) : s(t) {} FString ToString() const { return s; } };
struct FUTF8ToTCHAR { FString str; explicit FUTF8ToTCHAR(const char* t) { while (*t) str.Append(*t++); } };
#define UTF8_TO_TCHAR(s) (*FUTF8ToTCHAR(s).str)
#define TCHAR_TO_UTF8(s) FTCHARToUTF8(s).Get()
#define UE_LOG(Category, Level, ...) (void)0
struct FLinearColor { float R, G, B, A; constexpr FLinearColor(float r, float g, float b, float a = 1) : R(r), G(g), B(b), A(a) {} static const FLinearColor White, Black; FLinearColor operator*(float k) const { return {R * k, G * k, B * k, A * k}; } };
inline const FLinearColor FLinearColor::White{1, 1, 1}, FLinearColor::Black{0, 0, 0};
struct FVector2D { double X, Y; FVector2D(double x, double y) : X(x), Y(y) {} };
struct FRotator { double P = 0, Y = 0, R = 0; FRotator(double p, double y, double r) : P(p), Y(y), R(r) {} static const FRotator ZeroRotator; };
inline const FRotator FRotator::ZeroRotator{0, 0, 0};
struct FVector { double X, Y, Z; FVector(double x, double y, double z) : X(x), Y(y), Z(z) {} FVector operator-(const FVector& o) const { return {X - o.X, Y - o.Y, Z - o.Z}; } FRotator Rotation() const { return {0, 0, 0}; } static const FVector ZeroVector; };
inline const FVector FVector::ZeroVector{0, 0, 0};
template <class T> struct TObjectPtr { T* p = nullptr; TObjectPtr() {} TObjectPtr(T* t) : p(t) {} operator T*() const { return p; } T* operator->() const { return p; } };
class FTCHARToUTF8 { std::string u; public: explicit FTCHARToUTF8(const TCHAR* t) { while (*t) u.push_back((char)*t++); } const char* Get() const { return u.c_str(); } };
#define TCHAR_TO_ANSI(s) FTCHARToUTF8(s).Get()
template <class T> struct TArray : std::vector<T> { using std::vector<T>::vector; int32 Num() const { return (int32)this->size(); } void Add(const T& t) { this->push_back(t); } };
struct FDelegateHandle { int id = 0; };
class UObject { public: virtual ~UObject() {} };
template <class T> const T* GetDefault() { static T d; return &d; }
template <class... A> struct TMulticast {
  std::vector<std::function<void(A...)>> fns;
  template <class O, class F> FDelegateHandle AddUObject(O* o, F f) { fns.push_back([o, f](A... a) { (o->*f)(a...); }); return {(int)fns.size()}; }
  void Remove(FDelegateHandle) {}
  void Broadcast(A... a) { for (auto& f : fns) f(a...); }
};
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(Name, T1, P1) struct Name : TMulticast<T1> {};
