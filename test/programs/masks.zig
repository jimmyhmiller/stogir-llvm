extern fn printf(format: [*:0]const u8, ...) c_int;
fn count(comptime n: usize, m: @Vector(n, bool)) callconv(.@"inline") usize { return total(n, m); }
noinline fn total(comptime n: usize, m: @Vector(n, bool)) usize {
    var k: usize = 0;
    const bits: [n]bool = m;
    for (bits, 0..) |b, i| { if (b) k += i + 1; }
    return k;
}
fn over(comptime n: usize, text: *const [n]u8, least: u8) usize {
    const v: @Vector(n, u8) = text.*;
    return count(n, v > @as(@Vector(n, u8), @splat(least)));
}
pub export fn main() c_int {
    const text = "The quick brown fox jumps over the lazy dog, 12 times or more ok";
    for ("a mz") |c| {
        _ = printf("%zu %zu %zu %zu\n", over(8, text[0..8], c), over(16, text[3..19], c), over(32, text[9..41], c), over(64, text[0..64], c));
    }
    return 0;
}
