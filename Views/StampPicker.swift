//  StampPicker.swift
//  图章选择器：英文/中文两组，点选后写回 ViewModel 并切到图章工具。

import SwiftUI

/// 单个图章的视觉预览（胶囊/圆角矩形 + 描边/实心 + 图标 + 文字）。
struct StampPreviewView: View {
    let preset: StampPreset
    let width: CGFloat
    let height: CGFloat

    var body: some View {
        let radius: CGFloat = preset.shape == 0 ? height / 2 : 6
        ZStack {
            RoundedRectangle(cornerRadius: radius)
                .fill(preset.filled == 1 ? preset.swiftColor : Color.clear)
            RoundedRectangle(cornerRadius: radius)
                .stroke(preset.filled == 1 ? Color.clear : preset.swiftColor, lineWidth: 1.4)
            HStack(spacing: 2) {
                if preset.icon == "check" {
                    Image(systemName: "checkmark").font(.system(size: height * 0.32, weight: .bold))
                } else if preset.icon == "cross" {
                    Image(systemName: "xmark").font(.system(size: height * 0.30, weight: .bold))
                }
                Text(preset.text)
                    .font(.system(size: height * 0.30, weight: .bold))
                    .lineLimit(1)
                    .minimumScaleFactor(0.6)
            }
            .foregroundColor(preset.filled == 1 ? .white : preset.swiftColor)
            .padding(.horizontal, 6)
        }
        .frame(width: width, height: height)
    }
}

/// 图章选择器内容：英文/中文两组网格。
struct StampPickerView: View {
    let onPick: (StampPreset) -> Void

    private let columns = [GridItem(.fixed(106)), GridItem(.fixed(106)), GridItem(.fixed(106)), GridItem(.fixed(106))]

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            Text("图章").font(.headline).padding(.horizontal, 14).padding(.top, 12).padding(.bottom, 4)
            ScrollView {
                VStack(alignment: .leading, spacing: 16) {
                    group(title: "英文图章", presets: StampPreset.english)
                    group(title: "中文图章", presets: StampPreset.chinese)
                }
                .padding(14)
            }
        }
        .frame(width: 470, height: 420)
    }

    private func group(title: String, presets: [StampPreset]) -> some View {
        VStack(alignment: .leading, spacing: 6) {
            Text(title).font(.caption).foregroundColor(.secondary)
            LazyVGrid(columns: columns, spacing: 4) {
                ForEach(presets) { p in
                    Button {
                        onPick(p)
                    } label: {
                        VStack(spacing: 3) {
                            StampPreviewView(preset: p, width: 106, height: 34)
                            Text(p.name).font(.system(size: 10)).foregroundColor(.secondary)
                        }
                    }
                    .buttonStyle(.plain)
                }
            }
        }
    }
}

/// 工具栏上的图章选择按钮：显示当前图章，点开弹出选择器。
struct StampPickerButton: View {
    @EnvironmentObject var vm: PDFEditorViewModel
    @State private var showing = false

    var body: some View {
        if let preset = vm.selectedStamp {
            Button {
                showing.toggle()
            } label: {
                HStack(spacing: 5) {
                    StampPreviewView(preset: preset, width: 44, height: 18)
                    Image(systemName: "chevron.down").font(.system(size: 9)).foregroundColor(.secondary)
                }
            }
            .buttonStyle(.plain)
            .help("选择图章")
            .popover(isPresented: $showing) {
                StampPickerView { p in
                    vm.selectStamp(p)
                    showing = false
                }
                .environmentObject(vm)
            }
        }
    }
}
