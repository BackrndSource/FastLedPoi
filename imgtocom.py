from PIL import Image, ImageFile
import serial
import time


def resizeImage(img: ImageFile, new_height: int) -> Image:
    width, height = img.size
    ratio = width / height
    new_width = int(ratio * new_height)
    return img.resize((new_width, new_height))


def rgb2hex(r, g, b):
    return "{:02x}{:02x}{:02x}".format(r, g, b)


img = resizeImage(Image.open("img/l4.png"), 36)
pixels = img.convert("RGB").load()
width, height = img.size

command = "a001"
for x in range(width):
    for y in range(height):
        command += rgb2hex(*pixels[x, y])

arduino = serial.Serial(port="COM9", baudrate=9600, timeout=0.01)

arduino.write(bytes(command, "utf-8"))


while True:
    data = arduino.readline()
    if data:
        print(arduino.readline())
