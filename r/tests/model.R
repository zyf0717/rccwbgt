library(rccwbgt)

cases <- read.csv("station.csv")
for (model in c("RCCD167L", "RCCD207", "RCC-NWS")) {
    rows <- cases[cases$model == model, ]
    stopifnot(nrow(rows) > 0L)
    input <- rows[, 3:10]
    expected <- rows[, 11:14]
    result <- calculate(input, model = model)
    stopifnot(all(result$status == 0L),
              all(abs(as.matrix(result[, names(expected)]) - as.matrix(expected)) < 1e-8),
              identical(result[1, ], calculate(input[1, ], model = model)))

    mixed <- rbind(input[1, ], input[1, ], input[2, ])
    mixed$wind_speed_m_s[2] <- NA_real_
    mixed_result <- calculate(mixed, model = model)
    stopifnot(identical(mixed_result$status, c(0L, 2L, 0L)),
              all(is.nan(unlist(mixed_result[2, -1]))),
              identical(mixed_result[-2, ]$wbgt_c, result$wbgt_c[1:2]),
              nrow(calculate(input[FALSE, ], model = model)) == 0L)

    calm <- input[1, ]
    calm$wind_speed_m_s <- 0
    stopifnot(calculate(calm, model = model)$status == if (model == "RCC-NWS") 0L else 2L)

    if (model == "RCCD167L") {
        stopifnot(identical(calculate(input), result),
                  inherits(try(calculate(input[FALSE, ], model = "RCCD"), silent = TRUE), "try-error"))
        constructed <- do.call(rccwbgt_input, as.list(input[1:2, ]))
        stopifnot(identical(calculate(constructed), result[1:2, ]))
        recycled <- rccwbgt_input(input$timestamp_utc_s[1:2], 0, 0, 30, 50, 1000, 2, 600)
        stopifnot(nrow(recycled) == 2L, identical(recycled$solar_w_m2, c(600, 600)))
    }
}
