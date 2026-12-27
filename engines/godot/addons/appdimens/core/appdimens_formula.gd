## Text formulas of the custom strategies ("base * pow(sw / 360, 0.8)"): the same language on every AppDimens platform.
## No loops, no assignments and no access to the engine, so a formula from the network cannot run code.
class_name AppDimensFormula
extends RefCounted

const SCREEN_NAMES: Array[String] = ["sw", "width", "height", "shortSide", "longSide", "diagonal", "perimeter", "aspectRatio", "density",
	"fontScale", "landscape", "portrait", "multiWindow", "phone", "tablet", "desktop", "tv", "watch", "car", "vr", "pi", "e",
	"ratio", "axis", "ref", "refWidth", "refHeight"]
const BASE := 27    # value variables come after the screen names: base, scaled, factor
const SCALED := 28
const FACTOR := 29
const _VALUE_NAMES: Array[String] = ["base", "scaled", "factor"]
const _MAX_DEPTH := 64       # nested parentheses, calls, signs, powers and "? :"
const _MAX_OPERATORS := 300  # in one formula: "1 + 1 + 1 …" is a tree as deep as it is long

enum _Op { NUM, VAR, NEG, NOT, COND, OR, AND, EQ, NE, LE, GE, LT, GT, ADD, SUB, MUL, DIV, MOD, POW,
	MIN, MAX, CLAMP, SQRT, EXP, ABS, LN, LOG10, LOG2, SIGN, FLOOR, CEIL, ROUND, LERP, STEP, SMOOTHSTEP }

const _MANY := 1 << 30
const _FUNCTIONS := {  # name: [operation, fewest arguments, most arguments]
	"min": [_Op.MIN, 1, _MANY], "max": [_Op.MAX, 1, _MANY], "clamp": [_Op.CLAMP, 3, 3], "pow": [_Op.POW, 2, 2], "sqrt": [_Op.SQRT, 1, 1],
	"exp": [_Op.EXP, 1, 1], "abs": [_Op.ABS, 1, 1], "ln": [_Op.LN, 1, 1], "log": [_Op.LN, 1, 1], "log10": [_Op.LOG10, 1, 1],
	"log2": [_Op.LOG2, 1, 1], "sign": [_Op.SIGN, 1, 1], "floor": [_Op.FLOOR, 1, 1], "ceil": [_Op.CEIL, 1, 1], "round": [_Op.ROUND, 1, 1],
	"lerp": [_Op.LERP, 3, 3], "step": [_Op.STEP, 2, 2], "smoothstep": [_Op.SMOOTHSTEP, 3, 3]}
const _LEVELS := [  # loosest first; two-character operators before their one-character prefixes
	[["||", _Op.OR]], [["&&", _Op.AND]],
	[["==", _Op.EQ], ["!=", _Op.NE], ["<=", _Op.LE], [">=", _Op.GE], ["<", _Op.LT], [">", _Op.GT]],
	[["+", _Op.ADD], ["-", _Op.SUB]], [["*", _Op.MUL], ["/", _Op.DIV], ["%", _Op.MOD]]]
const _COMPARISONS := 2

var source := ""
## "" when the text is valid, otherwise what is wrong and where.
var error := ""
var _root: Array = []          # a node is [operation, operand…]; the operand of NUM and VAR is a number and an index
var _coefficient: Array = []   # E when the formula is "base", "base * E" or "E * base" and E depends on the screen only
var _i := 0
var _depth := 0
var _operators := 0
var _with_values := true

## `with_values` false refuses base, scaled and factor, which the expression of a curve cannot read.
func _init(text: String, with_values := true) -> void:
	source = text
	_with_values = with_values
	_root = _ternary()
	_spaces()
	if error == "" and _i < source.length():
		_fail("unexpected '%s'" % source[_i])
	if error != "":
		_root = []
	elif _is_base(_root):
		_coefficient = [_Op.NUM, 1.0]
	elif _root[0] == _Op.MUL:
		if _is_base(_root[1]) and not _reads_values(_root[2]):
			_coefficient = _root[2]
		elif _is_base(_root[2]) and not _reads_values(_root[1]):
			_coefficient = _root[1]

## Value for a table of variables: SCREEN_NAMES in order, then base, scaled and factor.
func evaluate(variables: PackedFloat64Array) -> float:
	return _eval(_root, variables)

## True when the value is base × (a number that depends only on the screen), computed once per window.
func is_proportional() -> bool:
	return not _coefficient.is_empty()

func coefficient(variables: PackedFloat64Array) -> float:
	return _eval(_coefficient, variables)

static func _is_base(n: Array) -> bool:
	return n[0] == _Op.VAR and n[1] == BASE

static func _reads_values(n: Array) -> bool:
	if n[0] == _Op.NUM:
		return false
	if n[0] == _Op.VAR:
		return n[1] >= BASE
	for k in range(1, n.size()):
		if _reads_values(n[k]):
			return true
	return false

static func _eval(n: Array, v: PackedFloat64Array) -> float:
	match n[0]:
		_Op.NUM: return n[1]
		_Op.VAR: return v[n[1]]
		_Op.COND: return _eval(n[2], v) if _eval(n[1], v) != 0.0 else _eval(n[3], v)
	var a := _eval(n[1], v)
	match n[0]:
		_Op.NEG: return -a
		_Op.NOT: return 1.0 if a == 0.0 else 0.0
		_Op.SQRT: return sqrt(a)
		_Op.EXP: return exp(a)
		_Op.ABS: return absf(a)
		_Op.LN: return log(a)
		_Op.LOG10: return log(a) / log(10.0)
		_Op.LOG2: return log(a) / log(2.0)
		_Op.SIGN: return a if is_nan(a) else signf(a)
		_Op.FLOOR: return floorf(a)
		_Op.CEIL: return ceilf(a)
		_Op.ROUND: return floorf(a + 0.5)
		_Op.MIN, _Op.MAX:
			for k in range(2, n.size()):
				var x := _eval(n[k], v)
				a = minf(a, x) if n[0] == _Op.MIN else maxf(a, x)
			return a
	var b := _eval(n[2], v)
	match n[0]:
		_Op.OR: return 1.0 if a != 0.0 or b != 0.0 else 0.0
		_Op.AND: return 1.0 if a != 0.0 and b != 0.0 else 0.0
		_Op.EQ: return 1.0 if a == b else 0.0
		_Op.NE: return 1.0 if a != b else 0.0
		_Op.LE: return 1.0 if a <= b else 0.0
		_Op.GE: return 1.0 if a >= b else 0.0
		_Op.LT: return 1.0 if a < b else 0.0
		_Op.GT: return 1.0 if a > b else 0.0
		_Op.ADD: return a + b
		_Op.SUB: return a - b
		_Op.MUL: return a * b
		_Op.DIV: return a / b
		_Op.MOD: return fmod(a, b)
		_Op.POW: return pow(a, b)
		_Op.STEP: return 0.0 if b < a else 1.0
	var c := _eval(n[3], v)
	match n[0]:
		_Op.CLAMP: return maxf(b, minf(c, a))
		_Op.LERP: return a + (b - a) * c
	var t := clampf((c - a) / (b - a), 0.0, 1.0)  # SMOOTHSTEP
	return t * t * (3.0 - 2.0 * t)

# ── Parser. After an error every function returns a harmless node and `error` keeps the first message. ──

func _fail(message: String) -> Array:
	if error == "":
		error = "invalid formula at %d: %s in \"%s\"" % [_i, message, source]
	_i = source.length()
	return [_Op.NUM, NAN]

func _spaces() -> void:
	while _i < source.length() and source[_i] in " \t\r\n":
		_i += 1

func _eat(token: String) -> bool:
	_spaces()
	if source.substr(_i, token.length()) != token:
		return false
	_i += token.length()
	return true

func _ternary() -> Array:
	var n := _binary(0)
	if not _eat("?") or not _enter():
		return n
	var yes := _ternary()
	if not _eat(":"):
		return _fail("expected ':'")
	n = [_Op.COND, n, yes, _ternary()]
	_depth -= 1
	return n

## Reads the operators of `lowest` and tighter: one call for all of them, not one per level, so nesting needs little stack.
func _binary(lowest: int) -> Array:
	var n := _unary()
	var highest := _LEVELS.size() - 1
	while true:
		var op := -1
		var level := lowest
		while level <= highest:
			for candidate in _LEVELS[level]:
				if _eat(candidate[0]):
					op = candidate[1]
					break
			if op >= 0:
				break
			level += 1
		if op < 0:
			return n
		_operators += 1
		if _operators > _MAX_OPERATORS:
			return _fail("too many operators")
		n = [op, n, _binary(level + 1)]
		highest = level - 1 if level == _COMPARISONS else level  # a < b < c is an error
	return n

func _unary() -> Array:
	var sign_op := -1
	if _eat("-"):
		sign_op = _Op.NEG
	elif _eat("!"):
		sign_op = _Op.NOT
	elif not _eat("+"):
		var n := _primary()
		if not _eat("^") or not _enter():  # tighter than the unary minus on its left, right associative
			return n
		n = [_Op.POW, n, _unary()]
		_depth -= 1
		return n
	if not _enter():
		return [_Op.NUM, NAN]
	var operand := _unary()
	_depth -= 1
	return operand if sign_op < 0 else [sign_op, operand]

## One nested level more; false, with the error set, when there are too many.
func _enter() -> bool:
	_depth += 1
	if _depth > _MAX_DEPTH:
		_fail("nested too deeply")
		return false
	return true

func _primary() -> Array:
	if _eat("("):
		if not _enter():
			return [_Op.NUM, NAN]
		var inner := _ternary()
		_depth -= 1
		return inner if _eat(")") else _fail("expected ')'")
	if _i >= source.length():
		return _fail("unexpected end")
	var c := source[_i]
	if _is_digit(c) or c == ".":
		return _number()
	if not _is_letter(c):
		return _fail("unexpected '%s'" % c)
	var start := _i
	while _i < source.length() and (_is_letter(source[_i]) or _is_digit(source[_i])):
		_i += 1
	var name := source.substr(start, _i - start)
	if _eat("("):
		return _call(name)
	if name == "true" or name == "false":
		return [_Op.NUM, 1.0 if name == "true" else 0.0]
	var index := SCREEN_NAMES.find(name)
	if index < 0 and _with_values and name in _VALUE_NAMES:
		index = BASE + _VALUE_NAMES.find(name)
	return [_Op.VAR, index] if index >= 0 else _fail("unknown name '%s'" % name)

func _call(name: String) -> Array:
	var args: Array = []
	if not _enter():
		return [_Op.NUM, NAN]
	if not _eat(")"):
		args.append(_ternary())
		while _eat(","):
			args.append(_ternary())
		if not _eat(")"):
			return _fail("expected ')'")
	_depth -= 1
	if not _FUNCTIONS.has(name):
		return _fail("unknown function '%s'" % name)
	var f: Array = _FUNCTIONS[name]
	if args.size() < f[1] or args.size() > f[2]:
		return _fail("'%s' takes %d%s argument(s), got %d" % [name, f[1], "" if f[1] == f[2] else "+", args.size()])
	return [f[0]] + args

func _number() -> Array:
	var start := _i
	while _i < source.length() and (_is_digit(source[_i]) or source[_i] == "."):
		_i += 1
	if _i < source.length() and source[_i] in "eE":
		var j := _i + 1
		if j < source.length() and source[j] in "+-":
			j += 1
		if j < source.length() and _is_digit(source[j]):
			while j < source.length() and _is_digit(source[j]):
				j += 1
			_i = j
	var text := source.substr(start, _i - start)
	if text == "." or text.count(".") > 1:
		return _fail("bad number '%s'" % text)
	return [_Op.NUM, text.to_float()]

static func _is_digit(c: String) -> bool:
	return c >= "0" and c <= "9"

static func _is_letter(c: String) -> bool:
	return (c >= "a" and c <= "z") or (c >= "A" and c <= "Z") or c == "_"
