#include "pico_graphics.hpp"
#include "glm/glm/mat4x4.hpp"
#include "glm/glm/vec2.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm/gtx/matrix_transform_2d.hpp"
#include "helper.hpp"
#include "glm/glm/gtx/vec_swizzle.hpp"
#include <cmath>
#include <algorithm>
#include "pico/float.h"
#include "hardware/interp.h"

namespace pimoroni
{
	Picoboy_Pen::Picoboy_Pen(uint16_t width, uint16_t height, void *frame_buffer, uint16_t layers)
		: PicoGraphics(width, height, layers, frame_buffer)
	{
		if (this->frame_buffer == nullptr)
		{
			this->frame_buffer = (void *)(new uint8_t[buffer_size(width, height) * layers]);
		}
	}

	void Picoboy_Pen::set_palette(RGB *palette, const uint8_t length)
	{
		this->palette = palette;
		this->palette_size = length;
	}

	uint8_t Picoboy_Pen::encode_pixel(const RGB pixel)
	{
		if (this->palette_size == 0)
		{
			printf("ERROR: Tried to encode pixel when no palette is set");
			return 0;
		}

		return pixel.closest(this->palette, this->palette_size);
	}

	void Picoboy_Pen::set_pen(uint c)
	{
		this->color = c;
	}
	void Picoboy_Pen::set_pen(uint8_t r, uint8_t g, uint8_t b)
	{
		this->color = RGB(r, g, b).to_rgb565();
	}
	int Picoboy_Pen::create_pen(uint8_t r, uint8_t g, uint8_t b)
	{
		return RGB(r, g, b).to_rgb565();
	}

	void Picoboy_Pen::set_pixel(const Point &p)
	{
		uint16_t *buf = (uint16_t *)this->frame_buffer;
		buf += this->layer_offset;
		buf[p.y * bounds.w + p.x] = color;
	}
	void Picoboy_Pen::set_pixel_span(const Point &p, uint l)
	{
		uint16_t *buf = (uint16_t *)frame_buffer;
		buf += this->layer_offset;
		buf = &buf[p.y * bounds.w + p.x];

		while (l--)
		{
			*buf++ = color;
		}
	}

	void Picoboy_Pen::set_pixel(const Point pixel, RGB color)
	{
		set_pixel(pixel, color.to_rgb565());
	}

	void Picoboy_Pen::set_pixel(const Point pixel, RGB565 color)
	{
		uint16_t *buf = (uint16_t *)this->frame_buffer;
		buf += this->layer_offset;
		buf[pixel.y * bounds.w + pixel.x] = color;
	}

	void Picoboy_Pen::set_pixel_with_blend(const Point pixel, const RGB color, const uint8_t alpha)
	{
		uint16_t *buf = (uint16_t *)this->frame_buffer;
		buf += this->layer_offset;
		uint16_t *existing = buf + (pixel.y * bounds.w + pixel.x);
		*existing = RGB(RGB565(*existing)).blend(color, alpha).to_rgb565();
	}

	RGB Picoboy_Pen::get_pixel(const Point pixel)
	{
		uint16_t *buf = (uint16_t *)this->frame_buffer;
		buf += this->layer_offset;
		return RGB(RGB565(buf[pixel.y * bounds.w + pixel.x]));
	}

	void Picoboy_Pen::set_pixel(const Point pixel, const uint8_t index)
	{
		RGB color = this->palette[index];

		set_pixel(pixel, color);
	}

	void Picoboy_Pen::transform_layer(const uint8_t layer, glm::mat3 transformation)
	{
		if (auto it = this->transformations.find(layer); it != this->transformations.end())
		{
			it->second = transformation * it->second;
			return;
		}

		this->transformations[layer] = transformation;
	}

	void Picoboy_Pen::clear_transformations(const uint8_t layer)
	{
		this->transformations.erase(layer);
	}

// LSB of the fixed point value
#define UNIT_LSB 16
	// TODO: Implement source x and y
	void Picoboy_Pen::draw_block(const uint16_t *data, const int dx, const int dy, const int sx, const int sy, const uint16_t side_length, const glm::mat3 transformation)
	{
		float x_f = (float)dx;
		float y_f = (float)dy;
		float s_f = (float)side_length;

		// the four corners of the block
		// so I'm not iterating over the entire screen to draw a 10x10 block
		glm::mat4x3 corner_mat(x_f, y_f, 1.0,
							   x_f + s_f, y_f, 1.0,
							   x_f + s_f, y_f + s_f, 1.0,
							   x_f, y_f + s_f, 1.0);

		glm::mat4x3 res_corner_mat = transformation * corner_mat;

		glm::vec2 res_corners[4] = {
			glm::xy(corner_mat[0]),
			glm::xy(corner_mat[1]),
			glm::xy(corner_mat[2]),
			glm::xy(corner_mat[3])
		}

		helper::clockwise_sort(res_corners);

		float top = __FLT_MAX__;
		float left = __FLT_MAX__;
		float right = __FLT_MIN__;
		float bottom = __FLT_MIN__;

		for (auto vert in res_corners)
		{
			if (vert.x < left)
			{
				left = vert.x;
			}

			if (vert.x > right)
			{
				right = vert.x;
			}

			if (vert.y < top)
			{
				top = vert.y;
			}

			if (vert.y > bottom)
			{
				bottom = vert.y;
			}
		}

		int32_t top_q = float2fix(floorf(top), UNIT_LSB);
		int32_t left_q = float2fix(floorf(left), UNIT_LSB);
		int32_t right_q = float2fix(ceilf(right), UNIT_LSB);
		int32_t bottom_q = float2fix(ceilf(bottom), UNIT_LSB);

		int log_side_length = float2int_z(log2f(uint2float(side_length)));

		interp_config lane0_cfg = interp_default_config();
		interp_config_set_shift(&lane0_cfg, UNIT_LSB - 1); // -1 because 2 bytes per pixel
		interp_config_set_mask(&lane0_cfg, 1, 1 + (log_side_length - 1));
		interp_config_set_signed(&lane0_cfg, true);
		interp_config_set_add_raw(&lane0_cfg, true); // Add full accumulator to base with each POP
		interp_config lane1_cfg = interp_default_config();
		interp_config_set_shift(&lane1_cfg, UNIT_LSB - (1 + log_side_length));
		interp_config_set_mask(&lane1_cfg, 1 + log_side_length, 1 + (2 * log_side_length - 1));
		interp_config_set_signed(&lane1_cfg, true);
		interp_config_set_add_raw(&lane1_cfg, true);

		interp_set_config(interp0, 0, &lane0_cfg);
		interp_set_config(interp0, 1, &lane1_cfg);
		interp0->base[2] = (uint32_t)data;

		glm::mat3 inv_transf = glm::inverse(glm::translate(transformation, glm::vec2((float)dx, (float)dy)));

		interp0->base[0] = (int32_t)float2fix(inv_transf[0].x, UNIT_LSB);
		interp0->base[1] = (int32_t)float2fix(inv_transf[0].y, UNIT_LSB);

		int32_t row_u = float2fix(inv_transf[2].x, UNIT_LSB);
		int32_t row_v = float2fix(inv_transf[2].y, UNIT_LSB);

		int32_t incr_u = float2fix(inv_transf[1].x, UNIT_LSB);
		int32_t incr_v = float2fix(inv_transf[1].y, UNIT_LSB);

		printf("(%d, %d, %d, %d)\n", (int)(top_q >> UNIT_LSB), (int)(bottom_q >> UNIT_LSB), (int)(left_q >> UNIT_LSB), (int)(right_q >> UNIT_LSB));

		for (int32_t y1 = top_q >> UNIT_LSB; y1 < bottom_q >> UNIT_LSB; y1++)
		{
			interp0->accum[0] = row_u;
			interp0->accum[1] = row_v;

			row_u += incr_u;
			row_v += incr_v;

			for (int32_t x1 = left_q >> UNIT_LSB; x1 < right_q >> UNIT_LSB; x1++)
			{
				RGB565 color = RGB565(*(uint16_t *)(interp0->pop[2]));

				if (y1 < bounds.y || x1 < bounds.x || y1 >= bounds.y + bounds.h || x1 >= bounds.x + bounds.w)
				{
					continue;
				}

				RGB color_rgb = RGB(color);
				printf("(%d, %d), [%d, %d, %d]\n", (int)x1, (int)y1, (int)color_rgb.r, (int)color_rgb.g, (int)color_rgb.b);

				set_pixel(Point(x1, y1), color);
			}
		}
	}

	void Picoboy_Pen::frame_convert(PenType type, conversion_callback_func callback)
	{
		if (type == PEN_RGB565)
		{
			// Treat our void* frame_buffer as uint8_t
			uint16_t *src = (uint16_t *)frame_buffer;

			if (layers > 1)
			{
				// Assume only two layers for now
				// We can't use buffer_size because our pointer is uint16_t
				uint16_t *src_layer2 = src + this->bounds.w * this->bounds.h;

				frame_convert_rgb565(callback, [&]()
									 {
                    RGB565 c1 = *src++;
                    RGB565 c2 = *src_layer2++;
                    return c2 ? c2 : c1; });
			}
			else
			{
				frame_convert_rgb565(callback, [&]()
									 { return *src++; });
			}
		}
	}
}