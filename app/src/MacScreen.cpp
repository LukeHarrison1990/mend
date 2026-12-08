// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Luke Harrison and Mend contributors
//
// The main display's size, for the editor's first window on macOS. In a file of
// its own because Apple's headers declare a global Point and Rect, which clash
// with DPF's when both are visible.
#include <CoreGraphics/CoreGraphics.h>

bool mendMainScreenSizePoints(double& width, double& height)
{
    const CGRect r = CGDisplayBounds(CGMainDisplayID());
    width = r.size.width;
    height = r.size.height;
    return width > 200 && height > 200;
}
