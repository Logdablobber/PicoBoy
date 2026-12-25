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
	void Picoboy_Pen::draw_block(const uint16_t *data, const int dx, const int dy, const int sx, const int sy, const uint16_t side_length, helper::Transform transformation)
	{
		const float s_f = uint2float(side_length);
		

		// the four corners of the block
		// so I'm not iterating over the entire screen to draw a 10x10 block
		glm::mat4x3 corner_mat(0, 0, 1.0,
							   s_f, 0, 1.0,
							   s_f, s_f, 1.0,
							   0, s_f, 1.0);

		corner_mat = transformation.get() * corner_mat;

		float top = __FLT_MAX__;
		float left = __FLT_MAX__;
		float right = -__FLT_MAX__;
		float bottom = -__FLT_MAX__;

		for (int i = 0; i < 4; i++)
		{
			glm::vec3 vert = corner_mat[i];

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

		int32_t top_i = float2int_z(top) + dy;
		int32_t left_i = float2int_z(left) + dx;
		int32_t right_i = float2int_z(ceilf(right)) + dx;
		int32_t bottom_i = float2int_z(ceilf(bottom)) + dy;

		glm::mat3 inv_transf = transformation.get_inverse();

		glm::vec3 start = inv_transf * glm::vec3(left_i - dx + 0.5f, top_i - dy + 0.5f, 1.0f);

		const int log_side_length = float2int(log2f(int2float(side_length)));

		interp_config lane0_cfg = interp_default_config();
		interp_config_set_shift(&lane0_cfg, UNIT_LSB - 1); // -1 because 2 bytes per pixel
		interp_config_set_mask(&lane0_cfg, 1, 1 + (log_side_length - 1));
		interp_config_set_add_raw(&lane0_cfg, true); // Add full accumulator to base with each POP
		interp_config lane1_cfg = interp_default_config();
		interp_config_set_shift(&lane1_cfg, UNIT_LSB - (1 + log_side_length));
		interp_config_set_mask(&lane1_cfg, 1 + log_side_length, 1 + (2 * log_side_length - 1));
		interp_config_set_add_raw(&lane1_cfg, true);

		interp_set_config(interp0, 0, &lane0_cfg);
		interp_set_config(interp0, 1, &lane1_cfg);
		interp0->base[2] = (uintptr_t)data;

		int32_t du_dx = float2fix(inv_transf[0].x, UNIT_LSB);
		int32_t dv_dx = float2fix(inv_transf[0].y, UNIT_LSB);
		int32_t du_dy = float2fix(inv_transf[1].x, UNIT_LSB);
		int32_t dv_dy = float2fix(inv_transf[1].y, UNIT_LSB);

		interp0->base[0] = du_dx;
		interp0->base[1] = dv_dx;		

		int32_t row_u = float2fix(start.x, UNIT_LSB) + (sx << UNIT_LSB);
		int32_t row_v = float2fix(start.y, UNIT_LSB) + (sy << UNIT_LSB);

		const uint32_t limit = (uint32_t)side_length << UNIT_LSB;

		// Why does this single print statement fix the flickering? 
		// I FUCKING WISH I KNEW
		// FUCK YOU C++ 
		printf(" ");

		for (int32_t y1 = top_i; y1 < bottom_i; y1++)
		{
			interp0->accum[0] = row_u;
			interp0->accum[1] = row_v;

			row_u += du_dy;
			row_v += dv_dy;

			volatile uint16_t *buf = (uint16_t *)(this->frame_buffer) + this->layer_offset + y1 * bounds.w + left_i;

			for (int32_t x1 = left_i; x1 < right_i; x1++)
			{
				uint32_t u = interp0->accum[0];
				uint32_t v = interp0->accum[1];
				const uint16_t *color_ptr = (const uint16_t *)interp0->pop[2];

				buf++;

				if (u >= limit || v >= limit)
					continue;

				if (y1 < bounds.y || x1 < bounds.x || y1 >= bounds.y + bounds.h || x1 >= bounds.x + bounds.w)
				{
					continue;
				}

				*buf = *color_ptr;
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