CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -fPIC

# 如果你文件名不是 sound_seg_all.c，请替换
SRC = sound_seg.c
OBJ = sound_seg.o

# 编译目标
$(OBJ): $(SRC)
	$(CC) $(CFLAGS) -c $(SRC) -o $(OBJ)

# 清理中间文件
clean:
	rm -f *.o