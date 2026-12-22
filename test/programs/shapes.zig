const std = @import("std");
const Shape = union(enum) { square: f64, circle: f64, rect: struct { w: f64, h: f64 } };
fn area(s: Shape) f64 {
    return switch (s) { .square => |x| x * x, .circle => |r| 3.0 * r * r, .rect => |r| r.w * r.h };
}
fn parse(text: []const u8) !u32 {
    var n: u32 = 0;
    for (text) |c| {
        if (c < '0' or c > '9') return error.NotDigit;
        n = try std.math.add(u32, try std.math.mul(u32, n, 10), c - '0');
    }
    return n;
}
extern fn printf(format: [*:0]const u8, ...) c_int;
pub export fn main() c_int {
    const shapes = [_]Shape{ .{ .square = 3 }, .{ .circle = 2 }, .{ .rect = .{ .w = 2, .h = 5 } } };
    var total: f64 = 0;
    for (shapes) |s| total += area(s);
    _ = printf("%.1f\n", total);
    for ([_][]const u8{ "1234", "12x", "99999999999" }) |t| {
        if (parse(t)) |n| { _ = printf("%u\n", n); } else |e| { _ = printf("%s\n", @errorName(e).ptr); }
    }
    var sorted = [_]i32{ 5, -2, 9, 0, 7, 7, -8 };
    std.mem.sort(i32, &sorted, {}, std.sort.asc(i32));
    for (sorted) |x| _ = printf("%d ", x);
    _ = printf("\n");
    return 0;
}
