//  StampPresets.swift
//  图章预设：12 概念 × 中英两套，对应 SDK SetStampContent_UTF8 的参数。

import Foundation
import SwiftUI

/// 单个图章预设。视觉属性（图标/形状/填充/颜色/动态）共用，文字按语言区分。
struct StampPreset: Identifiable {
    let id: String          // 唯一标识，如 "APPROVED.en" / "APPROVED.zh"
    let name: String        // 中文名（UI 显示），如 "已通过"
    let text: String        // 主文字，如 "APPROVED" / "已通过"
    let icon: String        // "check" / "cross" / ""
    let shape: Int          // 0=胶囊 1=圆角矩形
    let filled: Int         // 0=描边 1=实心
    let rgb: (UInt8, UInt8, UInt8)
    let isDynamic: Bool     // 是否带「用户名 · 日期」动态行
    let lang: String        // "en" / "zh"

    var sdkColor: UInt32 {
        ArkoPage.makeRGBColor(withRed: rgb.0, green: rgb.1, blue: rgb.2)
    }

    var swiftColor: Color {
        Color(red: Double(rgb.0) / 255, green: Double(rgb.1) / 255, blue: Double(rgb.2) / 255)
    }
}

/// 单个图章概念（中英文字 + 共用视觉属性）。
private struct StampConcept {
    let name: String
    let en: String
    let zh: String
    let icon: String
    let shape: Int
    let filled: Int
    let rgb: (UInt8, UInt8, UInt8)
    let isDynamic: Bool
}

extension StampPreset {
    static let concepts: [StampConcept] = [
        StampConcept(name: "已通过", en: "APPROVED", zh: "已通过", icon: "check", shape: 0, filled: 0, rgb: (59, 182, 135), isDynamic: true),
        StampConcept(name: "已审核", en: "REVIEWED", zh: "已审核", icon: "", shape: 0, filled: 0, rgb: (56, 160, 255), isDynamic: true),
        StampConcept(name: "已修订", en: "REVISED", zh: "已修订", icon: "", shape: 0, filled: 0, rgb: (227, 108, 10), isDynamic: true),
        StampConcept(name: "已批准", en: "AUTHORIZED", zh: "已批准", icon: "", shape: 0, filled: 0, rgb: (59, 182, 135), isDynamic: true),
        StampConcept(name: "未批准", en: "NOT APPROVED", zh: "未批准", icon: "", shape: 1, filled: 0, rgb: (192, 64, 64), isDynamic: false),
        StampConcept(name: "机密", en: "CONFIDENTIAL", zh: "机密", icon: "", shape: 1, filled: 1, rgb: (192, 64, 64), isDynamic: false),
        StampConcept(name: "见证人", en: "WITNESS", zh: "见证人", icon: "", shape: 1, filled: 0, rgb: (144, 104, 194), isDynamic: false),
        StampConcept(name: "草稿", en: "DRAFT", zh: "草稿", icon: "", shape: 1, filled: 1, rgb: (56, 160, 255), isDynamic: false),
        StampConcept(name: "终稿", en: "FINAL", zh: "终稿", icon: "", shape: 1, filled: 1, rgb: (59, 182, 135), isDynamic: false),
        StampConcept(name: "在此签名", en: "SIGN HERE", zh: "在此签名", icon: "cross", shape: 1, filled: 0, rgb: (31, 78, 121), isDynamic: false),
        StampConcept(name: "在此开始", en: "INITIAL HERE", zh: "在此开始", icon: "cross", shape: 1, filled: 0, rgb: (31, 78, 121), isDynamic: false),
        StampConcept(name: "已完成", en: "COMPLETED", zh: "已完成", icon: "check", shape: 0, filled: 0, rgb: (59, 182, 135), isDynamic: true),
    ]

    static let all: [StampPreset] = concepts.flatMap { c in
        [StampPreset(id: "\(c.en).en", name: c.name, text: c.en, icon: c.icon, shape: c.shape, filled: c.filled, rgb: c.rgb, isDynamic: c.isDynamic, lang: "en"),
         StampPreset(id: "\(c.en).zh", name: c.name, text: c.zh, icon: c.icon, shape: c.shape, filled: c.filled, rgb: c.rgb, isDynamic: c.isDynamic, lang: "zh")]
    }

    static let english: [StampPreset] = all.filter { $0.lang == "en" }
    static let chinese: [StampPreset] = all.filter { $0.lang == "zh" }

    /// 动态行「用户名 · yyyy-MM-dd」。
    static func dynamicText() -> String {
        let fmt = DateFormatter()
        fmt.dateFormat = "yyyy-MM-dd"
        return "\(NSUserName()) · \(fmt.string(from: Date()))"
    }
}
