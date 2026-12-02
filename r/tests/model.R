library(rccwbgt)

cases <- read.csv("station.csv")
input <- cases[, 2:9]
expected <- cases[, 10:13]
result <- calculate(input)
stopifnot(all(result$status == 0L),
          all(abs(as.matrix(result[, names(expected)]) - as.matrix(expected)) < 1e-8))

mixed <- rbind(input[1, ], input[1, ], input[2, ])
mixed$wind_speed_m_s[2] <- NA_real_
result <- calculate(mixed)
stopifnot(identical(result$status, c(0L, 2L, 0L)),
          all(is.nan(unlist(result[2, -1]))),
          identical(result[-2, ]$wbgt_c, calculate(input[1:2, ])$wbgt_c))
stopifnot(nrow(calculate(input[FALSE, ])) == 0L)
constructed <- do.call(rccwbgt_input, as.list(input[1:2, ]))
stopifnot(identical(calculate(constructed), calculate(input[1:2, ])))
recycled <- rccwbgt_input(input$timestamp_utc_s[1:2], 0, 0, 30, 50, 1000, 2, 600)
stopifnot(nrow(recycled) == 2L, identical(recycled$solar_w_m2, c(600, 600)))
