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
		this->log_height = log2f((float)height);
		this->log_width = log2f((float)width);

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
		uint16_t *buf = (uint16_t *)this->frame_buffer;
		buf += this->layer_offset;
		buf[pixel.y * bounds.w + pixel.x] = color.to_rgb565();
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

	void Picoboy_Pen::draw_block(const RGB *data, const int x, const int y, const uint16_t width, const uint16_t height, const glm::mat3 transformation)
	{
		/*float x_f = (float)x;
		float y_f = (float)y;
		float w_f = (float)width;
		float h_f = (float)height;

		// TODO: make this sample textures

		// the four corners of the block
		// so I'm not iterating over the entire screen to draw a 10x10 block
		glm::mat4x3 corner_mat(x_f, y_f, 1.0,
							   x_f + w_f, y_f, 1.0,
							   x_f + w_f, y_f + h_f, 1.0,
							   x_f, y_f + h_f, 1.0);

		interp_config lane0_cfg = interp_default_config();
		interp_config_set_shift(&lane0_cfg, UNIT_LSB - 1); // -1 because 2 bytes per pixel
		interp_config_set_mask(&lane0_cfg, 1, 1 + (this->log_width - 1));
		interp_config_set_add_raw(&lane0_cfg, true); // Add full accumulator to base with each POP
		interp_config lane1_cfg = interp_default_config();
		interp_config_set_shift(&lane1_cfg, UNIT_LSB - (1 + LOG_IMAGE_SIZE));
		interp_config_set_mask(&lane1_cfg, 1 + LOG_IMAGE_SIZE, 1 + (2 * LOG_IMAGE_SIZE - 1));
		interp_config_set_add_raw(&lane1_cfg, true);*/

		glm::mat3 final_transf = glm::translate(transformation, glm::vec2((float)x, (float)y));

		// TODO: fixed point?
		for (int y1 = 0; y1 < height; y1++)
		{
			float y1_f = (float)y1;

			for (int x1 = 0; x1 < width; x1++)
			{
				float x1_f = (float)x1;

				// all four vertices of the initial pixel unit rect as a 4x4 matrix in clockwise order
				glm::mat4x3 vert_mat(x1_f, y1_f, 0.0,
									x1_f + 1.0, y1_f, 0.0,
									x1_f + 1.0, y1_f + 1.0, 0.0,
									x1_f, y1_f + 1.0, 0.0);


				glm::mat4x3 res_vert_mat = final_transf * vert_mat;

				glm::vec2 res_verts[4] = {
					glm::xy(res_vert_mat[0]),
					glm::xy(res_vert_mat[1]),
					glm::xy(res_vert_mat[2]),
					glm::xy(res_vert_mat[3])};

				helper::sort_clockwise(res_verts);

				float top = bounds.y + bounds.h;
				float left = bounds.x + bounds.w;
				float right = bounds.x;
				float bottom = bounds.y;

				for (auto vert : res_verts)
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

				for (uint16_t y2 = (uint16_t)top; y2 < (uint16_t)std::ceil(bottom); y2++)
				{
					for (uint16_t x2 = (uint16_t)left; x2 < (uint16_t)std::ceil(right); x2++)
					{
						uint8_t alpha = (uint8_t)(255.0 * helper::area_in_rect(glm::vec2((float)x2, (float)y2), glm::vec2(1.0), res_verts, 4));

						set_pixel_with_blend(Point(x2, y2), data[y1 * width + x1], alpha);
					}
				}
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