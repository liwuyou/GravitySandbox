# 新建build文件夹
mkdir build
# 进入到build目录
cd build
# 生成Makefile
cmake -G "MinGW Makefiles" ..
# 编译代码，生成可执行文件
mingw32-make.exe
# 执行文件main.exe是输出的可执行程序，名字可改
.\main