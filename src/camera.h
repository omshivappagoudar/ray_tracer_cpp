#ifndef CAMERA_H
#define CAMERA_H

#include "general.h"
#include "hittable.h"
#include "material.h"

class camera {
    public:

        // Create the image

        double aspect_ratio = 1.0; // Aspect ratio of image
        int image_width = 100; // Rendered image width
        int samples_per_pixel = 10; // Anti-aliasing, how many samples of adjacent squares are taken
        int max_depth = 10; // Maximum number of ray bounces into scene

        double vfov = 90.0; // Vertical field of view in degrees
        point3 lookfrom = point3(0,0,0); // Point camera is looking from
        point3 lookat = point3(0,0,-1); // Point camera is looking at
        vec3 vup = vec3(0,1,0); // Up, always

        double defocus_angle = 0; // Variation angle of rays through each pixel
        double focus_dist = 10; // Distance from lookfrom_point to perpendicular plane of perfect focus


        void render(const hittable& world) {

            initialize();

            std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";

            for(int j = 0; j < image_height; j++) {

                std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
                
                for(int i = 0; i < image_width; i++) {

                    color pixel_color(0, 0, 0);

                    for (int sample = 0; sample < samples_per_pixel; sample++) {

                        ray r = get_ray(i, j);
                        pixel_color += ray_color(r, max_depth, world);

                    }
                    write_color(std::cout, pixel_samples_scale * pixel_color); 

                }
            }

        std::clog << "\rDone.                 \n";
        }

    private:
        
        int image_height;   // Rendered image height
        double pixel_samples_scale; // Color scale factor for a sum of pixel samples
        point3 camera_center;       // Camera center
        point3 pixel00_loc; // Location of pixel (0,0,0)
        vec3 pixel_delta_u; // Offset to pixel to the right
        vec3 pixel_delta_v; // Offset to pixel below
        vec3 u, v, w; // Camera frame basis vectors
        vec3 defocus_disk_u; // Defocus disk horizontal radius
        vec3 defocus_disk_v; // Defocus disk vertical radius

        void initialize() {

            // Calculate the image height based on the aspect ratio

            image_height = int(image_width / aspect_ratio);
            image_height = (image_height < 1) ? 1 : image_height;
            pixel_samples_scale = 1.0 / samples_per_pixel;

            // World

            camera_center = lookfrom;

            // Camera

            auto theta = degrees_to_radians(vfov);
            auto h = std::tan(theta/2);
            auto viewport_height = 2.0 * h * focus_dist;
            auto viewport_width = viewport_height * (double(image_width)/image_height);
            
            // Calculate the basis vectors u, v, w
            
            w = unit_vector(lookfrom - lookat);
            u = unit_vector(cross(vup, w));
            v = cross(w, u);

            // Calculate viewport vectors Vu and Vv

            auto viewport_u = viewport_width * u;
            auto viewport_v = -viewport_height * v;

            // Calulate delta vectors

            pixel_delta_u = viewport_u / image_width;
            pixel_delta_v = viewport_v / image_height;

            // Calculate position of the upper left pixel

            auto viewport_upper_left = camera_center - (focus_dist * w) - (viewport_u / 2) - (viewport_v / 2);
            pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

            // Calculate the defocus disk basis vectors.
            
            auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
            defocus_disk_u = u * defocus_radius;
            defocus_disk_v = v * defocus_radius;

        }

        ray get_ray(int i, int j) const {
            // Construct a camera ray originating from the defocus disk and directed at a random point around i, j

            vec3 offset = sample_square();
            point3 pixel_sample = pixel00_loc + (i + offset.x()) * (pixel_delta_u) + (j + offset.y()) * (pixel_delta_v);

            point3 ray_origin = (defocus_angle <= 0) ? camera_center : defocus_disk_sample();
            vec3 ray_direction = pixel_sample - ray_origin;
            double ray_time = random_double(); // Random time for motion blur

            return ray(ray_origin, ray_direction, ray_time);
        }

        vec3 sample_square() const { // Returns a random point in the [-.5, .5] [-.5, .5] unit square
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }

        point3 defocus_disk_sample() const {
            // Returns a random point in the camera defocus disk
            auto p = random_in_unit_disk();
            return camera_center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
        }

        color ray_color(const ray& r, int depth, const hittable& world) const {

            // Prevents infinite recursion (limits recursion depth)
            if (depth <= 0) {
                return color(0, 0, 0);
            }

            hit_record rec;
            if (world.hit(r, interval(0.001, infinity), rec)) {
                ray scattered;
                color attenuation;

                if(rec.mat->scatter(r, rec, attenuation, scattered)) {
                    return attenuation * ray_color(scattered, depth - 1, world);
                }

                return color(0, 0, 0);
            }

            vec3 unit_direction = unit_vector(r.direction());
            auto a = 0.5 * (unit_direction.y() + 1.0);
            return ((1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0));

        }

};


#endif