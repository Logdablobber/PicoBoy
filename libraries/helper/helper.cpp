#include "helper.hpp"
#include <cstdio>
#include "glm/common.hpp"

namespace helper
{
	bool clockwise_less(glm::vec2 p1, glm::vec2 p2, glm::vec2 center)
	{
		if (p1.x - center.x >= 0 && p2.x - center.x < 0)
		{
			return true;
		}
		if (p1.x - center.x < 0 && p2.x - center.x >= 0)
		{
			return false;
		}
		if (p1.x - center.x == 0 && p2.x - center.x == 0)
		{
			if (p1.y - center.y >= 0 || p2.y - center.y >= 0)
			{
				return p1.y > p2.y;
			}
			return p2.y > p1.y;
		}

		// compute cross product
		float det = (p1.x - center.x) * (p2.y - center.y) - (p2.x - center.x) * (p1.y - center.y);
		if (det < 0)
		{
			return true;
		}
		if (det > 0)
		{
			return false;
		}

		// a and b on same line
		// check which is closer to the center
		int d1 = (p1.x - center.x) * (p1.x - center.x) + (p1.y - center.y) * (p1.y - center.y);
		int d2 = (p2.x - center.x) * (p2.x - center.x) + (p2.y - center.y) * (p2.y - center.y);
		return d1 > d2;
	}

	void sort_clockwise(glm::vec2 points[4])
	{
		glm::vec2 center = accumulate(points, points + 4, glm::vec2(0.0)) * 0.25f;

		sort(points, points + 4, [&center](glm::vec2 a, glm::vec2 b)
			 { return clockwise_less(a, b, center); });
	}

	float area_in_rect(glm::vec2 top_left, glm::vec2 size, glm::vec2 *verts, uint16_t vert_count)
	{
		std::vector<glm::vec2> clipped_verts = {};

		// the vertical and horizontal reciprocals of (p1 - p2)
		float v_recips[vert_count];
		float h_recips[vert_count];

		// top edge
		for (int i = 0; i < vert_count; i++)
		{
			glm::vec2 *vert1 = &verts[i];
			glm::vec2 *vert2 = &verts[i == vert_count - 1 ? 0 : i + 1];

			v_recips[i] = 1.0 / (vert2->x - vert1->x);
			h_recips[i] = 1.0 / (vert2->y - vert1->y);

			if (float t = (top_left.y - vert1->y) * h_recips[i]; t >= 0 && t <= 1)
			{
				clipped_verts.push_back(glm::vec2(vert1->x + t * (vert2->x - vert1->x), top_left.y));
			}
		}

		// right edge
		for (int i = 0; i < vert_count; i++)
		{
			glm::vec2 *vert1 = &verts[i];
			glm::vec2 *vert2 = &verts[i == vert_count - 1 ? 0 : i + 1];

			if (float t = (top_left.x + size.x - vert1->x) * v_recips[i]; t >= 0 && t <= 1)
			{
				clipped_verts.push_back(glm::vec2(top_left.x + size.x, vert1->y + t * (vert2->y - vert1->y)));
			}
		}

		// bottom edge
		for (int i = 0; i < vert_count; i++)
		{
			glm::vec2 *vert1 = &verts[i];
			glm::vec2 *vert2 = &verts[i == vert_count - 1 ? 0 : i + 1];

			if (float t = (top_left.y + size.y - vert1->y) * h_recips[i]; t >= 0 && t <= 1)
			{
				clipped_verts.push_back(glm::vec2(vert1->x + t * (vert2->x - vert1->x), top_left.y + size.y));
			}
		}

		// left edge
		for (int i = 0; i < vert_count; i++)
		{
			glm::vec2 *vert1 = &verts[i];
			glm::vec2 *vert2 = &verts[i == vert_count - 1 ? 0 : i + 1];

			if (float t = (top_left.x - vert1->x) * v_recips[i]; t >= 0 && t <= 1)
			{
				clipped_verts.push_back(glm::vec2(top_left.x, vert1->y + t * (vert2->y - vert1->y)));
			}
		}

		uint8_t clipped_vert_count = clipped_verts.size();

		if (clipped_vert_count < 3)
		{
			return 0.0;
		}

		float area = 0;
		for (int i = 0; i < clipped_vert_count; i++)
		{
			glm::vec2 *vert1 = &clipped_verts[i];
			glm::vec2 *vert2 = &clipped_verts[i == clipped_vert_count - 1 ? 0 : i + 1];

			area += (vert1->x * vert2->y) - (vert2->x * vert1->y);
		}

		return abs(area);
	}

	void Transform::mult(glm::mat3 other) {
		this->matrix = other * this->matrix;
		if (this->inverse.has_value()) {
			this->inverse = glm::inverse(this->matrix);
		}
	}

	glm::mat3 Transform::get() {
		return this->matrix;
	}

	glm::mat3 Transform::get_inverse() {
		if (!this->inverse.has_value()) {
			this->inverse = glm::inverse(this->matrix);
		} 

		return *this->inverse;
	}
}