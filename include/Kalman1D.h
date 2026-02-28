#ifndef KALMAN_1D_H
#define KALMAN_1D_H
class Kalman1D{
 public:

 Kalman1D(float process_noise, float measurement_noise);
 void reset(float intial_value = 0.0f );
 float update(float measurement);
 float estimated_value() const;
 float estimated_uncertainty() const;
 
 private:
 float m_xhat; // estimate state
 float m_R; //Measurement noise
 float m_Q; //process noise
 float m_P; //estimated uncertainty
};
#endif