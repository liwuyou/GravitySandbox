#ifndef __MY_FUNCTION_H__
#define __MY_FUNCTION_H__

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

    double drag_coefficient;  //空气阻力系数
    double gravity;  //重力加速度

    int num_ball;  // 球的数量
    double ball_max_radius;  // 球的最大半径
    double ball_min_radius;  // 球的最小半径

} World;  

typedef struct {
    int id; // 球的唯一标识符
    double x;  // 球心的x坐标
    double y;  // 球心的y坐标
    double vx; // 球在x方向上的速度
    double vy; // 球在y方向上的速度
    double radius; // 球的半径
    double mass;   // 球的质量
} Ball;

void initialize_world(World* world);
Ball* initialize_balls(World* world);
void initialize_ball_sub(Ball* ball, int id, double x, double y, double radius, double mass);
void test_world();


#endif // __MY_FUNCTION_H__