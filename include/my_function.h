#ifndef __MY_FUNCTION_H__
#define __MY_FUNCTION_H__

#include <stdbool.h>  // 添加头文件以使用bool类型和相关函数
#include <math.h>    // 添加头文件以使用sqrt函数

void my_function(); //测试函数声明


typedef struct {
    // 默认以左下角为坐标原点，x轴向右，y轴向上
    double x;  //沙盒的长度
    double y;  //沙盒的宽度

    double time_step;  //时间步长
    double time_total; //总模拟时间
    double time_current; //当前模拟时间
    double time_step_max;  // 根据物理限制自动计算或手动设置的最大时间步长

    double ball_e; //球碰撞后的恢复系数
    double wall_e; //墙碰撞后的恢复系数
    double wall_coefficient; // 墙的摩擦力系数

    double drag_coefficient;  //空气阻力系数
    double gravity;  //重力加速度

    int num_ball;  // 球的数量
    double ball_max_radius;  // 球的最大半径
    double ball_min_radius;  // 球的最小半径
    int max_balls_per_partition; //每个分区的最大球数量
    int num_ball_max; //沙盒中允许的最大球数量

    int capacity;      // 当前动态数组分配的容量

    double m; //对沙盒进行分区，每个分区的大小为m*m
    int num_partition_x; //沙盒在x方向上的分区数量
    int num_partition_y; //沙盒在y方向上的分区数量

} World;  

typedef struct {
    int id; // 球的唯一标识符
    double x;  // 球心的x坐标
    double y;  // 球心的y坐标
    double vx; // 球在x方向上的速度
    double vy; // 球在y方向上的速度
    double vx_max; // 球在x方向上的最大速度
    double vy_max; // 球在y方向上的最大速度
    double radius; // 球的半径
    double mass;   // 球的质量
    
    double vx_min_compare; // 球在x方向上速度绝对值小于vx_min时，设置为0，避免长时间的微小速度导致的性能问题
    double vy_min_compare; // 球在y方向上速度绝对值小于vy_min时，设置为0，避免长时间的微小速度导致的性能问题

    int partition_x; // 球所在的分区的x索引
    int partition_y; // 球所在的分区的y索引

    int color; // 球的颜色，例如RGB值的组合
} Ball;

void initialize_world(World* world);  // 初始化沙盒参数
Ball* initialize_balls(World* world);  // 根据world->num_ball的数量初始化球，返回一个指向动态分配的Ball数组的指针，调用者需要负责释放内存
void initialize_ball_sub(World* world, Ball* ball, int id, double x, double y, double radius, double mass);  //小球初始化子函数
void test_world(); // 测试函数，创建一个World实例，调用initialize_world和initialize_balls，并打印一些信息来验证它们的正确性
bool check_overlap(Ball* balls, int num_balls, double x, double y, double radius);  // 检查新球是否与现有球重叠，返回true表示有重叠，false表示没有重叠

void status_update(World* world, Ball* balls) ; // 小球状态更新函数，根据物理规律更新小球的位置和速度等


#endif // __MY_FUNCTION_H__