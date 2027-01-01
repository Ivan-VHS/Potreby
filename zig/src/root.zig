const std = @import("std");

export fn ivhs_potreby_zig_abi_version() callconv(.c) u32 {
    return 1;
}

/// Deterministic saturating i32 addition for fixed-point simulation values.
/// Status: 0 exact result, 1 null output, 2 saturated high, 3 saturated low.
export fn ivhs_potreby_saturating_add_i32(
    left: i32,
    right: i32,
    out: ?*i32,
) callconv(.c) u8 {
    const destination = out orelse return 1;
    const sum = @as(i64, left) + @as(i64, right);
    if (sum > std.math.maxInt(i32)) {
        destination.* = std.math.maxInt(i32);
        return 2;
    }
    if (sum < std.math.minInt(i32)) {
        destination.* = std.math.minInt(i32);
        return 3;
    }
    destination.* = @intCast(sum);
    return 0;
}

test "fixed-point addition is exact in range" {
    var result: i32 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_potreby_saturating_add_i32(1200, -200, &result));
    try std.testing.expectEqual(@as(i32, 1000), result);
}

test "fixed-point addition saturates deterministically" {
    var result: i32 = 0;
    try std.testing.expectEqual(@as(u8, 2), ivhs_potreby_saturating_add_i32(std.math.maxInt(i32), 1, &result));
    try std.testing.expectEqual(std.math.maxInt(i32), result);
    try std.testing.expectEqual(@as(u8, 3), ivhs_potreby_saturating_add_i32(std.math.minInt(i32), -1, &result));
    try std.testing.expectEqual(std.math.minInt(i32), result);
    try std.testing.expectEqual(@as(u8, 1), ivhs_potreby_saturating_add_i32(1, 1, null));
}
