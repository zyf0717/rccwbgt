use rccwbgt::{Input, Model, Output, Status, calculate, calculate_batch};

fn temperatures(row: Output) -> [f64; 4] {
    [
        row.psychrometric_wet_bulb_c,
        row.natural_wet_bulb_c,
        row.globe_temperature_c,
        row.wbgt_c,
    ]
}

#[test]
fn scalar_and_batch_match_station_references() {
    for (name, model) in [
        ("RCCD167L", Model::Rccd167L),
        ("RCCD207", Model::Rccd207),
        ("RCC-NWS", Model::RccNws),
    ] {
        let mut inputs = Vec::new();
        let mut expected = Vec::new();
        for line in include_str!("station.csv").lines().skip(1) {
            let mut fields = line.split(',');
            let id = fields.next().unwrap();
            if fields.next().unwrap() != name {
                continue;
            }
            let mut number = || fields.next().unwrap().parse::<f64>().unwrap();
            inputs.push(Input {
                timestamp_utc_s: number(),
                latitude_deg_north: number(),
                longitude_deg_east: number(),
                air_temperature_c: number(),
                relative_humidity_percent: number(),
                pressure_hpa: number(),
                wind_speed_m_s: number(),
                solar_w_m2: number(),
            });
            expected.push((id, [number(), number(), number(), number()]));
        }

        assert!(!inputs.is_empty(), "{name}");
        let outputs = calculate_batch(model, &inputs);
        assert_eq!(outputs.len(), inputs.len());
        for ((input, row), (id, reference)) in inputs.iter().zip(outputs).zip(expected) {
            assert_eq!(row, calculate(model, input), "{name} {id}");
            assert_eq!(row.status, Status::OK, "{name} {id}");
            for (value, target) in temperatures(row).into_iter().zip(reference) {
                assert!(
                    (value - target).abs() < 1e-8,
                    "{name} {id}: {value} vs {target}"
                );
            }
        }
    }
}

#[test]
fn failed_rows_preserve_status_and_position() {
    let weather = Input {
        timestamp_utc_s: 1710914400.0,
        latitude_deg_north: 0.0,
        longitude_deg_east: 0.0,
        air_temperature_c: 29.0,
        relative_humidity_percent: 75.0,
        pressure_hpa: 1005.0,
        wind_speed_m_s: 0.3,
        solar_w_m2: 0.49,
    };
    let calm = Input {
        wind_speed_m_s: 0.0,
        ..weather
    };
    let twilight = Input {
        solar_w_m2: 0.5,
        ..weather
    };
    let overflow = Input {
        timestamp_utc_s: 1709208000.0,
        solar_w_m2: f64::MAX,
        ..weather
    };
    let model = Model::Rccd207;
    assert!(calculate_batch(model, &[]).is_empty());
    assert_eq!(calculate(Model::RccNws, &calm).status, Status::OK);
    let inputs = [calm, twilight, overflow, weather];
    let rows = calculate_batch(model, &inputs);
    let failures = [
        Status::INVALID_INPUT,
        Status::OUTSIDE_MODEL_DOMAIN,
        Status::NUMERIC_ERROR,
    ];
    for (i, status) in failures.into_iter().enumerate() {
        for row in [rows[i], calculate(model, &inputs[i])] {
            assert_eq!(row.status, status);
            assert!(temperatures(row).into_iter().all(f64::is_nan));
        }
    }
    assert_eq!(rows[3], calculate(model, &weather));
}
