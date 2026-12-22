// Each thread's own variables: numbers, a list read past its start, and one with an address taken.
const std = @import("std");
extern fn printf(format: [*:0]const u8, ...) c_int;

threadlocal var count: u64 = 3;
threadlocal var list: [16]u32 = @splat(7);
threadlocal var none: ?*u64 = null;

noinline fn step(k: usize) u64 {
    count += k;
    list[5] += @intCast(k);
    list[k % 16] ^= @intCast(count);
    if (none == null) none = &count;
    return none.?.* +% list[5];
}
fn run(out: *u64, seed: usize) void {
    for (0..100) |k| out.* = out.* *% 31 +% step(k * seed);
}

pub export fn main() c_int {
    var out: [5]u64 = @splat(0);
    var threads: [4]std.Thread = undefined;
    for (&threads, 1..) |*t, k| t.* = std.Thread.spawn(.{}, run, .{ &out[k], k }) catch return 1;
    run(&out[0], 9);
    for (threads) |t| t.join();
    for (out) |x| _ = printf("%016llx\n", x);
    return 0;
}
