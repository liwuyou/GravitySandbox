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
注意，必须在有DLL文件的同级目录运行exe文件


# 编译和运行
在VScode里，按F5即可。