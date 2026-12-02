import CRCCWBGT
import Foundation
import XCTest

final class ConsumerTests: XCTestCase {
    func testStationCases() throws {
        let csv = URL(fileURLWithPath: #filePath)
            .deletingLastPathComponent()
            .appendingPathComponent("../../../station.csv")
        let contents = try String(contentsOf: csv, encoding: .utf8)
        let rows = contents.split(whereSeparator: \.isNewline).dropFirst().map { row in
            row.split(separator: ",")
        }
        let models: [(Substring, rccwbgt_model)] = [
            ("RCCD167L", rccwbgt_model(RCCWBGT_MODEL_RCCD167L)),
            ("RCCD207", rccwbgt_model(RCCWBGT_MODEL_RCCD207)),
            ("RCC-NWS", rccwbgt_model(RCCWBGT_MODEL_RCC_NWS)),
        ]
        for (name, model) in models {
            let cases = rows.filter { $0[1] == name }.map { row in
                row.dropFirst(2).compactMap { Double($0) }
            }
            XCTAssertFalse(cases.isEmpty, String(name))
            XCTAssertTrue(cases.allSatisfy { $0.count == 12 })
            var inputs = cases.map { row in
                rccwbgt_input_v1(timestamp_utc_s: row[0], latitude_deg_north: row[1],
                                 longitude_deg_east: row[2], air_temperature_c: row[3],
                                 relative_humidity_percent: row[4], pressure_hpa: row[5],
                                 wind_speed_m_s: row[6], solar_w_m2: row[7])
            }
            inputs.append(rccwbgt_input_v1())
            var outputs = Array(repeating: rccwbgt_output_v1(), count: inputs.count)
            XCTAssertEqual(rccwbgt_calculate_batch_v1(model, inputs, &outputs, inputs.count), 0)
            for (index, row) in cases.enumerated() {
                let result = outputs[index]
                XCTAssertEqual(result.status, 0)
                XCTAssertEqual(result.psychrometric_wet_bulb_c, row[8], accuracy: 1e-8)
                XCTAssertEqual(result.natural_wet_bulb_c, row[9], accuracy: 1e-8)
                XCTAssertEqual(result.globe_temperature_c, row[10], accuracy: 1e-8)
                XCTAssertEqual(result.wbgt_c, row[11], accuracy: 1e-8)

                var input = inputs[index]
                var scalar = rccwbgt_output_v1()
                XCTAssertEqual(rccwbgt_calculate_v1(model, &input, &scalar), 0)
                XCTAssertEqual(scalar.psychrometric_wet_bulb_c, result.psychrometric_wet_bulb_c)
                XCTAssertEqual(scalar.natural_wet_bulb_c, result.natural_wet_bulb_c)
                XCTAssertEqual(scalar.globe_temperature_c, result.globe_temperature_c)
                XCTAssertEqual(scalar.wbgt_c, result.wbgt_c)
            }
            XCTAssertEqual(outputs.last?.status, 2)
            XCTAssertTrue(outputs.last?.wbgt_c.isNaN == true)
        }
        XCTAssertEqual(rccwbgt_calculate_batch_v1(-1, nil, nil, 0), 1)
    }
}
