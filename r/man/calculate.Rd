\name{calculate}
\alias{calculate}
\alias{rccwbgt_input}
\title{Estimate outdoor wet bulb globe temperature}
\usage{
calculate(input, model = "RCCD167L")

rccwbgt_input(timestamp_utc_s, latitude_deg_north, longitude_deg_east,
              air_temperature_c, relative_humidity_percent, pressure_hpa,
              wind_speed_m_s, solar_w_m2)
}
\arguments{
  \item{input}{Data frame with the eight numeric weather columns named below.}
  \item{model}{One of \code{"RCCD167L"}, \code{"RCCD207"}, or \code{"RCC-NWS"}.}
  \item{timestamp_utc_s}{Unix seconds in UTC at the observation instant or averaging midpoint.}
  \item{latitude_deg_north}{Latitude in degrees north.}
  \item{longitude_deg_east}{Longitude in degrees east.}
  \item{air_temperature_c}{Dry-bulb air temperature in degrees Celsius.}
  \item{relative_humidity_percent}{Relative humidity in percent, greater than zero and at most 100.}
  \item{pressure_hpa}{Station pressure in hPa.}
  \item{wind_speed_m_s}{Wind speed at exposure height in m/s. RCC-NWS accepts zero. The other models require positive wind.}
  \item{solar_w_m2}{Nonnegative global horizontal irradiance in W/m².
  Values below 0.5 W/m² are treated as zero in the calculations.}
}
\description{
Estimates the psychrometric wet bulb, natural wet bulb, globe temperature,
and outdoor wet bulb globe temperature using the selected RCC model.
}
\value{
\code{rccwbgt_input()} returns a data frame of weather observations and
recycles scalar inputs to the common vector length.
\code{calculate()} returns a data frame in input order with integer
\code{status} and four numeric columns in degrees Celsius:
\code{psychrometric_wet_bulb_c}, \code{natural_wet_bulb_c},
\code{globe_temperature_c}, and \code{wbgt_c}. Failed rows have NaN
temperatures. Status is 0 for success, 2 for invalid input, 3 for a
numerical failure, and 4 for irradiance of at least 0.5 W/m² at a solar
zenith angle of 87 degrees or greater.
}
\examples{
weather <- rccwbgt_input(1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800)
calculate(weather)
}
