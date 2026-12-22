// Numbers of more than 64 bits: Zig writes those that fit 64 in a way of its own.
extern fn printf(format: [*:0]const u8, ...) c_int;

noinline fn within(x: i96) bool {
    return x >= 0 and x <= 0xFFFFFFFFFFFFFFFF;
}
noinline fn mixed(x: u128, y: i128) u128 {
    return (x ^ 0x8000000000000000) +% @as(u128, @bitCast(y *% -0x8000000000000001)) +% 0xFFFFFFFFFFFFFFFE;
}
const table = [_]u128{ 1, 0x7FFFFFFFFFFFFFFF, 0x8000000000000000, 0xFFFFFFFFFFFFFFFF, 0x10000000000000000, @bitCast(@as(i128, -1)), @bitCast(@as(i128, -0x8000000000000000)) };
noinline fn spread(x: u128) u128 {
    const both = @Vector(2, u128){ x, x ^ 5 } +% @as(@Vector(2, u128), @splat(0xF000000000000000));
    return both[0] ^ (both[1] << 3);
}
noinline fn show(x: u128) void {
    _ = printf("%016llx %016llx\n", @as(u64, @truncate(x >> 64)), @as(u64, @truncate(x)));
}

pub export fn main() c_int {
    for ([_]i96{ -1, 0, 1, 0x8000000000000000, 0xFFFFFFFFFFFFFFFF, 0x10000000000000000 }) |x| _ = printf("%d ", @as(c_int, @intFromBool(within(x))));
    _ = printf("\n");
    for (table, 0..) |x, k| {
        show(x);
        show(mixed(x, @intCast(k)));
        show(spread(x));
    }
    return 0;
}
