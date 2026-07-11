"""Generate a simple 16-color cartoon icon of a person reading a book with speech lines."""
from PIL import Image, ImageDraw

def draw_icon(size):
    img = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    
    if size == 32:
        # Background - soft blue circle
        d.ellipse([0, 0, 31, 31], fill=(70, 130, 180, 255))
        
        # Head - skin colored circle
        d.ellipse([6, 3, 14, 11], fill=(255, 200, 150, 255), outline=(80, 50, 20, 255))
        
        # Hair
        d.arc([5, 2, 15, 10], 180, 0, fill=(60, 30, 10, 255), width=2)
        
        # Body/shoulders
        d.polygon([(7, 12), (13, 12), (16, 18), (4, 18)], fill=(180, 50, 50, 255))
        
        # Book - open book shape
        d.polygon([(4, 18), (14, 16), (14, 24), (4, 26)], fill=(255, 255, 220, 255), outline=(80, 50, 20, 255))
        d.polygon([(14, 16), (24, 18), (24, 26), (14, 24)], fill=(255, 255, 200, 255), outline=(80, 50, 20, 255))
        # Book spine
        d.line([(14, 16), (14, 24)], fill=(80, 50, 20, 255), width=1)
        # Book lines (text)
        d.line([(6, 20), (12, 19)], fill=(100, 100, 100, 255))
        d.line([(6, 22), (12, 21)], fill=(100, 100, 100, 255))
        d.line([(16, 19), (22, 20)], fill=(100, 100, 100, 255))
        d.line([(16, 21), (22, 22)], fill=(100, 100, 100, 255))
        
        # Speech/sound waves (3 curved lines coming from mouth area)
        d.arc([16, 4, 22, 12], -45, 45, fill=(255, 255, 255, 255), width=1)
        d.arc([19, 3, 27, 13], -45, 45, fill=(255, 255, 255, 255), width=1)
        d.arc([22, 2, 31, 14], -45, 45, fill=(255, 255, 255, 255), width=1)
    
    elif size == 16:
        # Simplified version for 16x16
        # Background
        d.ellipse([0, 0, 15, 15], fill=(70, 130, 180, 255))
        
        # Head
        d.ellipse([3, 1, 7, 5], fill=(255, 200, 150, 255))
        
        # Body
        d.polygon([(3, 6), (7, 6), (9, 9), (1, 9)], fill=(180, 50, 50, 255))
        
        # Book
        d.polygon([(2, 9), (7, 8), (7, 13), (2, 14)], fill=(255, 255, 220, 255))
        d.polygon([(7, 8), (13, 9), (13, 14), (7, 13)], fill=(255, 255, 200, 255))
        
        # Speech waves
        d.arc([9, 1, 13, 6], -45, 45, fill=(255, 255, 255, 255), width=1)
        d.arc([11, 0, 15, 7], -45, 45, fill=(255, 255, 255, 255), width=1)
    
    elif size == 48:
        # Larger version with more detail
        d.ellipse([0, 0, 47, 47], fill=(70, 130, 180, 255))
        
        # Head
        d.ellipse([9, 4, 22, 17], fill=(255, 200, 150, 255), outline=(80, 50, 20, 255))
        
        # Hair
        d.arc([8, 2, 23, 14], 180, 0, fill=(60, 30, 10, 255), width=3)
        d.line([(9, 8), (9, 13)], fill=(60, 30, 10, 255), width=2)
        
        # Eye
        d.ellipse([13, 8, 15, 10], fill=(40, 40, 40, 255))
        
        # Smile
        d.arc([12, 10, 18, 15], 0, 180, fill=(80, 50, 20, 255), width=1)
        
        # Body
        d.polygon([(10, 18), (21, 18), (26, 28), (5, 28)], fill=(180, 50, 50, 255))
        
        # Arms reaching to book
        d.line([(8, 22), (6, 30)], fill=(255, 200, 150, 255), width=3)
        d.line([(22, 22), (30, 28)], fill=(255, 200, 150, 255), width=3)
        
        # Book
        d.polygon([(5, 28), (22, 25), (22, 38), (5, 41)], fill=(255, 255, 220, 255), outline=(80, 50, 20, 255))
        d.polygon([(22, 25), (38, 28), (38, 41), (22, 38)], fill=(255, 255, 200, 255), outline=(80, 50, 20, 255))
        d.line([(22, 25), (22, 38)], fill=(80, 50, 20, 255), width=2)
        # Text lines
        for i in range(3):
            y = 30 + i * 3
            d.line([(8, y), (19, y-1)], fill=(100, 100, 100, 255))
            d.line([(25, y-1), (35, y)], fill=(100, 100, 100, 255))
        
        # Speech waves
        d.arc([24, 5, 34, 18], -50, 50, fill=(255, 255, 255, 255), width=2)
        d.arc([29, 3, 40, 19], -50, 50, fill=(255, 255, 255, 255), width=2)
        d.arc([34, 1, 47, 20], -50, 50, fill=(255, 255, 255, 255), width=2)
    
    return img

# Generate all sizes
img16 = draw_icon(16)
img32 = draw_icon(32)
img48 = draw_icon(48)

# Save as ICO with multiple sizes
img48.save(r'D:\code\ReadThis\src\app.ico', format='ICO', 
           sizes=[(16, 16), (32, 32), (48, 48)],
           append_images=[img32, img16])

print("Icon generated: src/app.ico")
