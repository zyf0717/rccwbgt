\name{calculate}
\alias{calculate}
\alias{rccwbgt_input}
\title{Estimate outdoor wet bulb globe temperature}
\usage{
calculate(input)

rccwbgt_input(timestamp_utc_s, latitude_deg_north, longitude_deg_east,
              air_temperature_c, relative_humidity_percent, pressure_hpa,
              wind_speed_m_s, solar_w_m2)
}
\arguments{
  \item{input}{Data frame with the numeric columns named below.}
  \item{timestamp_utc_s}{Unix seconds in UTC at the observation instant or averaging midpoint.}
  \item{latitude_deg_north}{Latitude in degrees north.}
  \item{longitude_deg_east}{Longitude in degrees east.}
  \item{air_temperature_c}{Dry-bulb air temperature in degrees Celsius.}
  \item{relative_humidity_percent}{Relative humidity in percent, greater than zero and at most 100.}
  \item{pressure_hpa}{Station pressure in hPa.}
  \item{wind_speed_m_s}{Positive wind speed at exposure height in m/s.}
  \item{solar_w_m2}{Global horizontal irradiance in W/m².}
}
\description{
Estimates the psychrometric wet bulb, natural wet bulb, globe temperature,
and outdoor wet bulb globe temperature with RCCD167L.
}
\value{
\code{rccwbgt_input()} returns a data frame and recycles scalar inputs.
\code{calculate()} returns one row per observation with integer \code{status}
and four temperature columns in degrees Celsius. Failed rows have NaN
temperatures. Status is 0 for success, 2 for invalid input, and 3 for a
numerical failure.
}
\examples{
weather <- rccwbgt_input(1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800)
calculate(weather)
}
