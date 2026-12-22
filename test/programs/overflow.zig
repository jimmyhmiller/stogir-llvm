// Whether each lane's sum, difference and product fits, and a number that assembly holds.
const std = @import("std");
const builtin = @import("builtin");
extern fn printf(format: [*:0]const u8, ...) c_int;

noinline fn each(comptime T: type, comptime n: comptime_int, a: @Vector(n, T), b: @Vector(n, T)) u64 {
    const U = std.meta.Int(.unsigned, @bitSizeOf(T));
    var r: u64 = 7;
    inline for (.{ @addWithOverflow(a, b), @subWithOverflow(a, b), @mulWithOverflow(a, b) }) |x| {
        const lanes: [n]U = @as(@Vector(n, U), @bitCast(x[0]));
        const over: [n]u1 = x[1];
        for (lanes, over) |lane, o| r = (r *% 0x9E3779B97F4A7C15) ^ (r >> 29) ^ lane ^ (@as(u64, o) << 63);
    }
    return r;
}

noinline fn moved(x: u64) u64 {
    return if (builtin.cpu.arch == .aarch64) asm ("add %[r], %[x], %[k]"
        : [r] "=r" (-> u64),
        : [x] "r" (x),
          [k] "I" (@as(u64, 64)),
    ) else asm ("addq %[k], %[r]"
        : [r] "=r" (-> u64),
        : [x] "0" (x),
          [k] "e" (@as(u64, 64)),
    );
}

// A constant where its bare number is asked for, and its negative.
noinline fn beside(x: *const [4]u64) u64 {
    return if (builtin.cpu.arch == .aarch64) asm ("ldr %[r], [%[x], #%[k:c]]"
        : [r] "=r" (-> u64),
        : [x] "r" (x),
          [k] "i" (@as(u64, 16)),
        : .{ .memory = true }) else asm ("movq %[k:c](%[x]), %[r]\n subq $%[k:n], %[r]"
        : [r] "=&r" (-> u64),
        : [x] "r" (x),
          [k] "i" (@as(u64, 16)),
        : .{ .memory = true }) - 16;
}

pub export fn main() c_int {
    _ = printf("beside: %llx\n", beside(&.{ 5, 6, 0x1234567890, 8 }));
    var numbers = std.Random.DefaultPrng.init(3);
    const random = numbers.random();
    inline for (.{ u8, i8, u16, i16, u32, i32, u64, i64 }) |T| {
        inline for (.{ 2, 4, 8, 16 }) |n| {
            var sum: u64 = 0;
            for (0..400) |k| {
                var a: [n]T = undefined;
                var b: [n]T = undefined;
                // Large and small ones, and those at the ends.
                for (&a, &b) |*x, *y| {
                    const s: std.math.Log2Int(T) = @intCast(k % @bitSizeOf(T));
                    x.* = if (random.int(u8) < 20) std.math.minInt(T) else random.int(T) >> s;
                    y.* = if (random.int(u8) < 20) std.math.maxInt(T) else random.int(T) >> (std.math.maxInt(std.math.Log2Int(T)) - s);
                }
                sum = sum *% 31 +% each(T, n, a, b);
            }
            _ = printf("%s x %d: %016llx\n", @typeName(T).ptr, @as(c_int, n), sum);
        }
    }
    _ = printf("%llu\n", moved(random.int(u32)));
    return 0;
}
