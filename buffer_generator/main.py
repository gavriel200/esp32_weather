from PIL import Image
import os

images_folder_path = "buffer_generator\\images\\"
buffers_c_file_path = "src\\buffers.c"
buffers_h_file_path = "src\\buffers.h"


def is_white(r, g, b):
    return r >= 240 and g >= 240 and b >= 240


def add_bit_to_buffer(current_buffer, white: bool, bit):
    return current_buffer | ((1 if white else 0) << bit)


def main():
    with open(buffers_c_file_path, "w", encoding="utf-8") as file:
        pass

    with open(buffers_c_file_path, "a", encoding="utf-8") as file:
        file.write('#include "buffers.h"\n\n\n')

    with open(buffers_h_file_path, "w", encoding="utf-8") as file:
        pass

    with open(buffers_h_file_path, "a", encoding="utf-8") as file:
        file.write("#pragma once\n#include <stdint.h>\n\n\n")

    images = os.listdir(images_folder_path)

    for image in images:
        img = Image.open(f"buffer_generator\\images\\{image}")
        width, height = img.size

        # Load the pixel map into memory (makes access incredibly fast)
        pixels = img.load()

        buffers = []
        current_buffer = 0x00
        bit = 8

        # Loop through every pixel
        for y in range(height):
            for x in range(width):
                bit -= 1
                pixel_data = pixels[x, y]
                r, g, b = pixel_data[:3]

                current_buffer = add_bit_to_buffer(
                    current_buffer, is_white(r, g, b), bit
                )

                if bit == 0:
                    buffers.append(current_buffer)
                    bit = 8
                    current_buffer = 0x00

        image_name = image.split(".")[0]
        with open(buffers_c_file_path, "a", encoding="utf-8") as file:
            file.write(f"// {image_name}\n")
            file.write(f"const uint16_t width_{image_name} = {width};\n")
            file.write(f"const uint16_t height_{image_name} = {height};\n")
            file.write(f"const uint8_t buf_{image_name}[] = " + "{")
            for buf in buffers:
                file.write(f"{hex(buf)},")
            file.write("};\n\n")

        with open(buffers_h_file_path, "a", encoding="utf-8") as file:
            file.write(f"// {image_name}\n")
            file.write(f"extern const uint16_t width_{image_name};\n")
            file.write(f"extern const uint16_t height_{image_name};\n")
            file.write(f"extern const uint8_t buf_{image_name}[];\n\n")


if __name__ == "__main__":
    main()
