#ifndef COURSE_SCORE_H
#define COURSE_SCORE_H

class Score {
public:
    Score();
    int points() const { return points_; }
    int rows() const { return rows_; }
    int level() const { return 1 + rows_ / 10; }
    double fall_ms() const;
    void add_rows(int cleared);

private:
    int points_;
    int rows_;
};

#endif // COURSE_SCORE_H
