#include"Kalman1D.h"

Kalman1D::Kalman1D(float process_noise, float measurement_noise):
m_xhat(0.0f),
m_Q(process_noise),
m_R(measurement_noise),
m_P(measurement_noise)
{}

void Kalman1D::reset(float initial_value){
    m_xhat=initial_value;
    m_P=m_R;
}

float Kalman1D::update(float measurement){
  float x_pred = m_xhat;
  float P_pred = m_P + m_Q;
  float k_gain = (P_pred)/(P_pred+m_R);

  m_xhat += k_gain*(measurement- x_pred);
  m_P = (1.0f-k_gain)*P_pred;

  return m_xhat;

}

float Kalman1D::estimated_value() const{
 return m_xhat;
}

float Kalman1D::estimated_uncertainty()const{
  return m_P;
}