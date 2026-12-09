/* Hor+ projection.
   Rowan stores the view cone as a horizontal angle and derives the vertical
   scale from the frame's height/width. On a frame wider than 4:3 that keeps
   the horizontal angle and squeezes the vertical one, which stretches the
   picture when the frame is then shown on a 21:9 panel. Hold the vertical
   tangent at the 4:3 value and let the horizontal tangent grow. A 4:3 frame
   is unchanged. MA_NO_HORPLUS=1 keeps the old horizontal-locked scale. */
#ifndef MA_HORPLUS_H
#define MA_HORPLUS_H
#include <stdlib.h>

static inline void ma_horplus(double fov_h, double height_over_width, double* out_fov_h, double* out_vert)
{
	const double hw43 = 0.75;
	const char* off = getenv("MA_NO_HORPLUS");
	int locked = !(off && off[0] && !(off[0] == '0' && off[1] == 0));
	if (locked && height_over_width > 0.01 && height_over_width < hw43 - 0.002 && fov_h > 0.0) {
		*out_vert = fov_h * hw43;
		*out_fov_h = fov_h * (hw43 / height_over_width);
	} else {
		*out_fov_h = fov_h;
		*out_vert = fov_h * (height_over_width > 0.0 ? height_over_width : hw43);
	}
}
#endif
