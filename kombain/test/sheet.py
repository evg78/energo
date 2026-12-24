import sys
from PIL import Image
fs=sys.argv[2:];n=len(fs);w=760;h=1026
im=Image.new('L',(w*min(n,3)+10*(min(n,3)-1),((n+2)//3)*(h+10)),120)
for i,f in enumerate(fs):im.paste(Image.open('test/shots/%s.png'%f).resize((w,h),Image.LANCZOS),((i%3)*(w+10),(i//3)*(h+10)))
im.save(sys.argv[1])
