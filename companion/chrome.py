"""Original surfaces only. Artwork and labels resolve through the game at runtime."""
from PIL import Image, ImageDraw

def slab(w,h,fill='#492418',edge='#BE7241',badge=0,round_=False):
    im=Image.new('RGBA',(w,h))
    pen=ImageDraw.Draw(im)
    def layer(n,c):
        if round_:
            pen.rounded_rectangle((n,n,w-1-n,h-1-n),(h-2*n)//2,c)
        else:
            pen.polygon([(n+17,n),(w-1-n,n),(w-18-n,h-1-n),(n,h-1-n)],c)
    layer(0,edge)
    layer(3,fill)
    if badge:
        pen.polygon([(22,5),(badge,5),(badge-17,h-6),(5,h-6)],'#ed6113')
    return im

def pill(w,h,on=False):
    return slab(w,h,'#ffdf46' if on else '#492418','#ffba34' if on else '#db9858',round_=True)

def panel(w,h):
    im=Image.new('RGBA',(w,h))
    ImageDraw.Draw(im).rounded_rectangle((0,0,w-1,h-1),14,'#301910','#FFB834',3)
    return im
