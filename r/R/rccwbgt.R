rccwbgt_input <- function(timestamp_utc_s, latitude_deg_north, longitude_deg_east,
                          air_temperature_c, relative_humidity_percent, pressure_hpa,
                          wind_speed_m_s, solar_w_m2) {
    columns <- list(timestamp_utc_s, latitude_deg_north, longitude_deg_east,
                             air_temperature_c, relative_humidity_percent, pressure_hpa,
                             wind_speed_m_s, solar_w_m2)
    names(columns) <- .input_names
    sizes <- lengths(columns)
    rows <- if (any(sizes == 0L)) 0L else max(sizes)
    if (any(sizes != 1L & sizes != rows)) {
        stop("inputs must be scalars or vectors of a common length")
    }
    as.data.frame(lapply(columns, rep_len, length.out = rows))
}

.input_names <- c(
    "timestamp_utc_s", "latitude_deg_north", "longitude_deg_east",
    "air_temperature_c", "relative_humidity_percent", "pressure_hpa",
    "wind_speed_m_s", "solar_w_m2"
)

calculate <- function(input, model = "RCCD167L") {
    model_id <- NA_integer_
    if (is.character(model) && length(model) == 1L) {
        model_id <- match(model, c("RCCD167L", "RCCD207", "RCC-NWS")) - 1L
    }
    if (is.na(model_id)) {
        stop("model must be RCCD167L, RCCD207, or RCC-NWS")
    }
    if (!is.data.frame(input) || !all(.input_names %in% names(input))) {
        stop("input must be a data frame with the required weather columns")
    }
    columns <- input[.input_names]
    if (!all(vapply(columns, function(x) is.numeric(x) && is.null(dim(x)), logical(1)))) {
        stop("weather columns must be numeric vectors")
    }
    columns <- lapply(columns, as.double)
    if (any(lengths(columns) != nrow(input))) {
        stop("weather columns must have the same number of rows")
    }
    as.data.frame(.Call(C_rccwbgt_rows, model_id, columns))
}
