#ifndef CORE_AI_COURSE_LINE_H
#define CORE_AI_COURSE_LINE_H

struct RunPoint {
    unsigned char type;
    unsigned char adjustments[3];
    float x;
    float z;
    float y;
    short side;
    signed char surface, material;
    float dist;
    float radius;
    float dirX;
    float dirZ;
    float angle;
};

struct RunLine {
    int count;
    RunPoint points[1];
};

struct CourseLines {
    int size;
    int headerPad;
    RunLine *lines[8];
};

class RaceCourse;

struct CourseLineAccessor {
    RaceCourse *course;
    CourseLines *courseLines;
    int active;

    int prepare();
};

int findRunLineSegment(CourseLines *cl, int lineIdx, int hintIdx, float dist, int *outNext, int *outPrev);
int isOnAltLineActive(CourseLineAccessor *self, int posIdx, float dist);

#endif
