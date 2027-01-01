
#include <string.h>
#include <math.h>
#include <vector>
#include <cstdlib>
#include <format>

#include "libraries/pico_display_28/pico_display_28.hpp"
#include "drivers/st7789/st7789.hpp"
#include "libraries/pico_graphics/pico_graphics.hpp"
#include "drivers/qwst_controller/qwst_controller.hpp"
#include "rgbled.hpp"
#include "button.hpp"
#include "pico/stdio.h"
#include "pico/binary_info.h"
#include "glm/glm/mat3x3.hpp"
#include "helper.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/matrix_transform_2d.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "pico/float.h"
#include "picoboy.hpp"
#include "tilemap.hpp"

using namespace pimoroni;
using namespace picoboy;

ST7789 st7789(320, 240, ROTATE_0, false, get_spi_pins(BG_SPI_FRONT));
Picoboy_Pen graphics(st7789.width, st7789.height, nullptr);

RGBLED led(PicoDisplay28::LED_R, PicoDisplay28::LED_G, PicoDisplay28::LED_B);

Button button_a(PicoDisplay28::A);
Button button_b(PicoDisplay28::B);
Button button_x(PicoDisplay28::X);
Button button_y(PicoDisplay28::Y);

QWSTController controller(i2c_default, PICO_DEFAULT_I2C_SDA_PIN, PICO_DEFAULT_I2C_SCL_PIN, DEFAULT_ADDRESS, true);

int main()
{
	stdio_init_all();

	printf("Booted!\n");

	char fpsbuf[512];			// Make sure buffer don't overflow
	int frame_counter;			// Counter for number of frames displayed
	uint64_t previous, current; // Microsecond timers
	float fps;					// Frames per second to display

	frame_counter = 0;

	st7789.set_backlight(255);
	led.set_rgb(0, 0, 0);

	TextureBlock texture(TEXTURE, TEXTURE_WIDTH, TEXTURE_HEIGHT);

	TileGrid grid(texture, 16, 16);

	TilePos background_def[25] = {TilePos(1, 1), TilePos(2, 1), TilePos(3, 1), TilePos(4, 1), TilePos(5, 1),
								  TilePos(1, 2), TilePos(2, 2), TilePos(3, 2), TilePos(4, 2), TilePos(5, 2),
								  TilePos(1, 3), TilePos(2, 3), TilePos(3, 3), TilePos(4, 3), TilePos(5, 3),
								  TilePos(1, 4), TilePos(2, 4), TilePos(3, 4), TilePos(4, 4), TilePos(5, 4),
								  TilePos(1, 5), TilePos(2, 5), TilePos(3, 5), TilePos(4, 5), TilePos(5, 5)};

	Background background(background_def, 5, 5);

	glm::mat3 transf(glm::rotate(glm::identity<glm::mat3>(), glm::quarter_pi<float>()));
	glm::mat3 step(glm::rotate(glm::identity<glm::mat3>(), 0.01f));

	struct pt
	{
		float x;
		float y;
		uint8_t r;
		float dx;
		float dy;
		uint16_t pen;
	};

	std::vector<pt> shapes;
	for (int i = 0; i < 100; i++)
	{
		pt shape;
		shape.x = rand() % graphics.bounds.w;
		shape.y = rand() % graphics.bounds.h;
		shape.r = (rand() % 10) + 3;
		shape.dx = float(rand() % 255) / 64.0f;
		shape.dy = float(rand() % 255) / 64.0f;
		shape.pen = graphics.create_pen(rand() % 255, rand() % 255, rand() % 255);
		shapes.push_back(shape);
	}

	Point text_location(0, 0);

	Pen BG = graphics.create_pen(120, 40, 60);
	Pen WHITE = graphics.create_pen(255, 255, 255);

	previous = time_us_64();

	while (true)
	{
		current = time_us_64();

		auto button_states = controller.read_buttons();

		if (button_states['Y'])
			text_location.x -= 1;
		if (button_states['A'])
			text_location.x += 1;

		if (button_states['X'])
			text_location.y -= 1;
		if (button_states['B'])
			text_location.y += 1;

		transf = step * transf;

		graphics.set_pen(BG);
		graphics.clear();

		for (auto &shape : shapes)
		{
			shape.x += shape.dx;
			shape.y += shape.dy;
			if ((shape.x - shape.r) < 0)
			{
				shape.dx *= -1;
				shape.x = shape.r;
			}
			if ((shape.x + shape.r) >= graphics.bounds.w)
			{
				shape.dx *= -1;
				shape.x = graphics.bounds.w - shape.r;
			}
			if ((shape.y - shape.r) < 0)
			{
				shape.dy *= -1;
				shape.y = shape.r;
			}
			if ((shape.y + shape.r) >= graphics.bounds.h)
			{
				shape.dy *= -1;
				shape.y = graphics.bounds.h - shape.r;
			}

			graphics.set_pen(shape.pen);
			graphics.circle(Point(shape.x, shape.y), shape.r);
		}

		grid.draw_background_transf(graphics, 100, 100, background, transf);

		// graphics.draw_transf_block(block, 100, 100, 32, 32, 128, 64, 64, transf);

		// graphics.draw_block(block, 10, 10, 128, 32, 32, 64, 64);

		// Since HSV takes a float from 0.0 to 1.0 indicating hue,
		// then we can divide millis by the number of milliseconds
		// we want a full colour cycle to take. 5000 = 5 sec
		RGB p = RGB::from_hsv((float)millis() / 5000.0f, 1.0f, 0.5f + sinf(millis() / 100.0f / 3.14159f) * 0.5f);

		led.set_rgb(p.r, p.g, p.b);

		frame_counter++;

		// Get the current time to calculate the elapsed time next
		fps = 1000000.0f / int642float(current - previous);
		sprintf(fpsbuf, "Frame = %d, FPS = %5.2f", frame_counter, fps);
		// Create output text

		graphics.set_pen(WHITE);
		graphics.text(fpsbuf, text_location, 320, 2);
		// Render Frame counter and FPS to screen

		// update screen
		st7789.update(&graphics);

		previous = current;
	}

	return 0;
}
