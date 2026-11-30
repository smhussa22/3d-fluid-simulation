#include "Scenario.hh"

#include "Boat.hh"

#include <algorithm>
#include <cmath>

Scenario make_scenario(int n, float lift, float spacing)
{

    Scenario scenario {};
    scenario.points.reserve(static_cast<std::size_t>(n) * static_cast<std::size_t>(n) * static_cast<std::size_t>(n));
    const float half_width { static_cast<float>(n) * spacing * 0.5f };
    const float margin { std::max(0.3f, 4.0f * spacing) }; // gap between the cube and the tank walls

    for (int x { 0 }; x < n; ++x)
    {

        for (int y { 0 }; y < n; ++y)
        {

            for (int z { 0 }; z < n; ++z)
            {

                scenario.points.emplace_back(-half_width + 0.5f * spacing + static_cast<float>(x) * spacing, 0.5f * spacing + lift + static_cast<float>(y) * spacing, -half_width + 0.5f * spacing + static_cast<float>(z) * spacing, 1.0f);

            }

        }

    }

    scenario.bounds_min = { -half_width - margin, 0.0f, -half_width - margin };
    scenario.bounds_max = { half_width + margin, static_cast<float>(n) * spacing + 1.0f + lift, half_width + margin };
    return scenario;

}

Scenario make_beach_scenario(float spacing, const Boat* boat)
{

    // the tank: 20 m long (x) and 12 m wide (z), with a metre of open water for the first 12 m and then a beach rising at about 8 degrees until it climbs out of the water
    constexpr float length { 20.0f };
    constexpr float width { 12.0f };
    constexpr float height { 2.5f };
    constexpr float water_depth { beach_water_depth };
    const float beach_start { 12.0f };
    const float beach_angle { 0.14f };

    Scenario scenario {};
    scenario.bounds_min = { 0.0f, 0.0f, -0.5f * width };
    scenario.bounds_max = { length, height, 0.5f * width };
    scenario.beach = true;
    scenario.beach_start = beach_start;
    scenario.beach_angle = beach_angle;

    // fill every lattice spot that is above the ground and below the water level (the ground is flat, then rises along the beach)
    const float tan_angle { std::tan(beach_angle) };

    for (float x { 0.5f * spacing }; x < length; x += spacing)
    {

        const float ground { std::max(0.0f, (x - beach_start) * tan_angle) };

        for (float y { ground + 0.5f * spacing }; y < water_depth; y += spacing)
        {

            for (float z { -0.5f * width + 0.5f * spacing }; z < 0.5f * width; z += spacing)
            {

                // the boat's hull takes the place of the water it displaces
                if (boat != nullptr && boat->contains({ x, y, z }, 0.5f * spacing))
                {

                    continue;

                }

                scenario.points.emplace_back(x, y, z, 1.0f);

            }

        }

    }

    return scenario;

}
