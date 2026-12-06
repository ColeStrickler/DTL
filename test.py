outfile = "./test.out"
lines = 704
line = 0



col_offsets = [4,8,12];

def write(addr, f):
    global line
    global lines
    if line == lines:
        exit(0)
    f.write(tohex(addr))  # #x includes '0x' prefixq
    line += 1



def tohex(addr):
    return f"{addr:#x}\n"



def truncate_28(x: int) -> int:
    return x & ((1 << 28) - 1)


def isEdge(a, abound):
    return a == 0 or a == abound-1



height = 400
width = 500


def pad(dim, dk, dmax):
    return (dim + dk - 1) < 0 or (dim + dk - 1) >= dmax

offset = [18,37,50,2,54,31,24,48]
x = 0
with open(outfile, "w") as f:
    for c_im  in range (0,2):
        for kh in range(0,3):
            for kw in range(0,3):
                for h in range(0, 398):
                    for w in range (0,498):
                            write( 4*(c_im*(height*width) + (h + kh)*(width) + (w + kw)), f)