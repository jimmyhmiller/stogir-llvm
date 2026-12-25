// Products that are the nearest number there is where they do not fit.
const std = @import("std");
extern fn printf(format: [*:0]const u8, ...) c_int;
fn of(comptime T: type, seed: u64) u64 {
    var x: u64 = seed;
    var sum: u64 = 0;
    for (0..40) |k| {
        x = x *% 6364136223846793005 +% 1442695040888963407;
        const a: T = @truncate(@as(std.meta.Int(@typeInfo(T).int.signedness, 64), @bitCast(x >> 3)) >> @intCast(k % 8 * @max(1, @bitSizeOf(T) / 8)));
        const b: T = @truncate(@as(std.meta.Int(@typeInfo(T).int.signedness, 64), @bitCast(x *% 31)) >> @intCast((k * 5) % 8 * @max(1, @bitSizeOf(T) / 8)));
        sum = sum *% 31 +% @as(u64, @bitCast(@as(i64, @truncate(@as(i128, a *| b)))));
    }
    return sum;
}
pub export fn main() c_int {
    _ = printf("%llx %llx %llx %llx\n", of(u8, 1), of(u16, 2), of(u32, 3), of(u64, 4));
    _ = printf("%llx %llx %llx %llx\n", of(i8, 1), of(i16, 2), of(i32, 3), of(i64, 4));
    _ = printf("%llx %llx\n", of(u7, 5), of(i23, 6));
    return 0;
}
