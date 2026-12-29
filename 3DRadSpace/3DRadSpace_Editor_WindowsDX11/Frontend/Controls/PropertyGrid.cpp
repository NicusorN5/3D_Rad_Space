#include "PropertyGrid.hpp"
#include "FieldControl.hpp"
#include "ColorBox.hpp"
#include "EventControl.hpp"
#include "FontControl.hpp"
#include "NumericTextbox.hpp"
#include "ModelControl.hpp"
#include "ObjectIDControl.hpp"
#include "TextureControl.hpp"
#include "SkyboxControl.hpp"
#include "SoundControl.hpp"
#include <Engine3DRadSpace/Content/Assets/FontAsset.hpp>
#include <Engine3DRadSpace/Content/Assets/ModelAsset.hpp>
#include <Engine3DRadSpace/Content/Assets/TextureAsset.hpp>
#include <Engine3DRadSpace/Content/Assets/SkyboxAsset.hpp>
#include <Engine3DRadSpace/Core/IGame.hpp>
#include <Engine3DRadSpace/Math/Color.hpp>
#include <Engine3DRadSpace/Math/Math.hpp>
#include <Engine3DRadSpace/Objects/ObjectID.hpp>
#include <Engine3DRadSpace/Objects/ObjectList.hpp>
#include <Engine3DRadSpace/Reflection/IReflectedFunction.hpp>
#include <Engine3DRadSpace/Reflection/Attribute.hpp>
#include <Commctrl.h>
#include <array>

using namespace Engine3DRadSpace;
using namespace Engine3DRadSpace::Audio;
using namespace Engine3DRadSpace::Content;
using namespace Engine3DRadSpace::Content::Assets;
using namespace Engine3DRadSpace::Math;
using namespace Engine3DRadSpace::Objects;
using namespace Engine3DRadSpace::Reflection;

PropertyGrid::PropertyGrid(
	HWND owner,
	HINSTANCE hInstance,
	int x,
	int y,
	IObject* object,
	ReflectedObject* objRefl,
	ContentManager* content
) :
	IControl(owner, hInstance),
	_content(content),
	_refl(objRefl),
	_object(object)
{
	window = owner;

	HDC hdc = GetDC(window);

	auto objList = _content->GetOwner()->RequireService<Objects::ObjectList>({});
	int windowWidth = x;

	for (auto field : (*objRefl))
	{
		if (field == nullptr) continue;

		if (dynamic_cast<IReflectedFunction*>(field) != nullptr)
			continue;

		if (dynamic_cast<Attribute*>(field) != nullptr)
			continue;

		auto setMax = [](int& v, int newValue)
			{
				if (newValue > v) v = newValue;
			};

		int px = x;
		int inc_y = 0;

		bool createGroup = field->Representation().Count() > 1;

		//create a group if the field is a quaternion.
		if (createGroup == false) createGroup = field->Representation()[0].Type == FieldRepresentationType::Quaternion;

		//Measure the length of fieldName, in pixels. DPI isn't considered.
		SIZE fieldNameSize;
		GetTextExtentPointA(hdc, field->FieldName().c_str(), int(field->FieldName().length()), &fieldNameSize);
		int textboxHeight = fieldNameSize.cy + 2;

		//Createa a group if necessary
		HWND currentGroup = nullptr;
		if (createGroup)
		{
			currentGroup = CreateWindowExA(
				0,
				"Button",
				field->FieldName().c_str(),
				BS_GROUPBOX | WS_VISIBLE | WS_CHILD,
				x,
				y,
				10,
				10,
				window,
				nullptr,
				hInstance,
				nullptr
			);

			px += 10;
			y += textboxHeight;
		}

		auto representations = field->Representation();
		for (int j = 0, fOffset = 0; j < representations.Count(); j++)
		{
			auto& repr = *(representations.begin() + j);

			if (repr.Type == FieldRepresentationType::None) continue;
			if (repr.Type == FieldRepresentationType::Function) continue;

			auto& fieldName = repr.Name.empty() ? field->FieldName() : repr.Name;

			//creates a Static control (aka Label)
			auto createLabel = [&](const std::string_view& text, int& size_x) -> HWND
			{
				SIZE size;
				GetTextExtentPointA(hdc, text.data(), int(text.length()), &size);

				size_x = size.cx;
				return CreateWindowExA(
					0,
					"Static",
					text.data(),
					WS_VISIBLE | WS_CHILD,
					px,
					y,
					size.cx + 10,
					25,
					window,
					nullptr,
					hInstance,
					nullptr
				);
			};

			//creates a Edit control (aka TextBox)
			auto createTextbox = [&](const char* value) -> HWND
			{
				return CreateWindowExA(
					0,
					"Edit",
					value,
					WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
					px,
					y,
					75,
					textboxHeight,
					window,
					nullptr,
					hInstance,
					nullptr
				);
			};

			//creates a edit control that only allows numbers
			auto createNumericTextbox = [&](const char* defValue) -> std::unique_ptr<IControl>
			{
				return std::make_unique<NumericTextbox>(window, hInstance, px, y, 75, textboxHeight, defValue);
			};

			//Value of the field, either from the object that's being edited, or a default value.
			const void* valuePtr = object != nullptr ? field->Get(object) : field->DefaultValue();

			auto ReadFieldAtOffset = [&]<typename T>() -> const T&
			{
				const auto& t = *reinterpret_cast<const T*>(reinterpret_cast<const std::byte*>(valuePtr) + fOffset);
				fOffset += sizeof(T);
				return t;
			};

			switch (repr.Type)
			{
			case FieldRepresentationType::Boolean:
			{
				int checkBoxLen = GetSystemMetrics(SM_CXMENUCHECK);
				HWND checkBox = CreateWindowExA(
					0,
					"Button",
					fieldName.data(),
					BS_AUTOCHECKBOX | WS_VISIBLE | WS_CHILD,
					px,
					y,
					fieldNameSize.cx + 25,
					25,
					window,
					nullptr,
					hInstance,
					nullptr
				);
				bool value = ReadFieldAtOffset.operator()<bool>();
				SendMessageA(checkBox, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED, 0);

				auto control = std::make_unique<FieldControl<bool>>(window, hInstance, [checkBox]()
					{
						return SendMessageA(checkBox, BM_GETCHECK, 0, 0) == BST_CHECKED;
					});
				control->AddWindow(checkBox);
				windows.emplace_back(std::move(control));

				setMax(inc_y, 30);
				px += fieldNameSize.cx + checkBoxLen + 5;
				break;
			}
			case FieldRepresentationType::Integer:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				int64_t value = 0;
				switch (field->TypeSize() / field->Representation().Count())
				{
					case sizeof(int8_t): value = ReadFieldAtOffset.operator()<int8_t>(); break;
					case sizeof(int16_t): value = ReadFieldAtOffset.operator()<int16_t>(); break;
					case sizeof(int32_t): value = ReadFieldAtOffset.operator()<int32_t>(); break;
					case sizeof(int64_t): value = ReadFieldAtOffset.operator()<int64_t>(); break;
					default: throw std::logic_error("Unknown signed type");
				}

				std::string initialValue = std::to_string(value);
				auto editor = createNumericTextbox(initialValue.c_str());
				HWND edit = *static_cast<NumericTextbox*>(editor.get());
				size_t valueSize = field->TypeSize() / field->Representation().Count();
				auto control = std::make_unique<FieldControl<int64_t>>(window, hInstance, [edit, valueSize]()
					{
						int length = GetWindowTextLengthA(edit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(edit, text.data(), length + 1);
						if (valueSize == sizeof(int8_t) || valueSize == sizeof(int16_t)) return static_cast<int64_t>(std::stoi(text));
						if (valueSize == sizeof(int32_t)) return static_cast<int64_t>(std::stol(text));
						return std::stoll(text);
					});
				control->AddWindow(label);
				control->AddWindow(edit);
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				px += 80;
				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Unsigned:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				uint64_t value = 0;
				switch (field->TypeSize() / field->Representation().Count())
				{
					case sizeof(uint8_t): value = ReadFieldAtOffset.operator()<uint8_t>(); break;
					case sizeof(uint16_t): value = ReadFieldAtOffset.operator()<uint16_t>(); break;
					case sizeof(uint32_t): value = ReadFieldAtOffset.operator()<uint32_t>(); break;
					case sizeof(uint64_t): value = ReadFieldAtOffset.operator()<uint64_t>(); break;
					default: throw std::logic_error("Unknown unsigned type");
				}

				std::string initialValue = std::to_string(value);
				auto editor = createNumericTextbox(initialValue.c_str());
				HWND edit = *static_cast<NumericTextbox*>(editor.get());
				size_t valueSize = field->TypeSize() / field->Representation().Count();
				auto control = std::make_unique<FieldControl<uint64_t>>(window, hInstance, [edit, valueSize]()
					{
						int length = GetWindowTextLengthA(edit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(edit, text.data(), length + 1);
						if (valueSize <= sizeof(uint32_t)) return static_cast<uint64_t>(std::stoul(text));
						return std::stoull(text);
					});
				control->AddWindow(label);
				control->AddWindow(edit);
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				px += 80;
				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Float:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				double value = 0;
				switch (field->TypeSize() / field->Representation().Count())
				{
					case sizeof(float): value = ReadFieldAtOffset.operator()<float>(); break;
					case sizeof(double): value = ReadFieldAtOffset.operator()<double>(); break;
					default: throw std::logic_error("unknown floating point type");
				}

				std::string initialValue = std::to_string(value);
				auto editor = createNumericTextbox(initialValue.c_str());
				HWND edit = *static_cast<NumericTextbox*>(editor.get());
				size_t valueSize = field->TypeSize() / field->Representation().Count();
				auto control = std::make_unique<FieldControl<double>>(window, hInstance, [edit, valueSize]()
					{
						int length = GetWindowTextLengthA(edit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(edit, text.data(), length + 1);
						if (valueSize == sizeof(float)) return static_cast<double>(std::stof(text));
						return std::stod(text);
					});
				control->AddWindow(label);
				control->AddWindow(edit);
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				px += 80;
				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Quaternion:
			{
				auto value = ReadFieldAtOffset.operator()<Quaternion>();
				auto eulerAngles = value.ToYawPitchRoll();
				std::array<std::string, 3> initialValues = {
					std::to_string(Math::ToDegrees(eulerAngles.X)),
					std::to_string(Math::ToDegrees(eulerAngles.Y)),
					std::to_string(Math::ToDegrees(eulerAngles.Z))
				};

				std::array<HWND, 3> labels{};
				std::array<HWND, 3> edits{};
				std::array<std::unique_ptr<IControl>, 3> editors{};
				const std::array<const char*, 3> componentNames = { "X", "Y", "Z" };
				for (size_t component = 0; component < edits.size(); ++component)
				{
					int sx;
					labels[component] = createLabel(componentNames[component], sx);
					px += sx + 5;
					editors[component] = createNumericTextbox(initialValues[component].c_str());
					edits[component] = *static_cast<NumericTextbox*>(editors[component].get());
					px += 80;
				}

				auto control = std::make_unique<FieldControl<Quaternion>>(window, hInstance, [edits]()
					{
						std::array<float, 3> angles{};
						char text[256] = {};
						for (size_t component = 0; component < edits.size(); ++component)
						{
							GetWindowTextA(edits[component], text, static_cast<int>(sizeof(text)));
							angles[component] = Math::ToRadians(std::stof(text));
							text[0] = '\0';
						}
						return Quaternion::FromYawPitchRoll(angles[0], angles[1], angles[2]);
					});
				for (size_t component = 0; component < edits.size(); ++component)
				{
					control->AddWindow(labels[component]);
					control->AddWindow(edits[component]);
					control->AddControl(std::move(editors[component]));
				}
				windows.emplace_back(std::move(control));

				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::String:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				const std::string& value = ReadFieldAtOffset.operator()<std::string>();
				HWND edit = createTextbox(value.c_str());
				auto control = std::make_unique<FieldControl<std::string>>(window, hInstance, [edit]()
					{
						int length = GetWindowTextLengthA(edit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(edit, text.data(), length + 1);
						text.resize(static_cast<size_t>(length));
						return text;
					});
				control->AddWindow(label);
				control->AddWindow(edit);
				windows.emplace_back(std::move(control));

				px += sx + 5;
				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Image:
			{
				auto value = ReadFieldAtOffset.operator()<AssetID<Assets::TextureAsset>>();
				auto editor = std::make_unique<TextureControl>(window, hInstance, _content, value, fieldName.data(), x, y);
				TextureControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<AssetID<TextureAsset>>>(window, hInstance, [editorPtr]()
					{
						return editorPtr->AssetReference;
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::Model:
			{
				auto value = ReadFieldAtOffset.operator()<AssetID<ModelAsset>>();
				auto editor = std::make_unique<ModelControl>(window, hInstance, _content, value, fieldName.data(), x, y);
				ModelControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<AssetID<ModelAsset>>>(window, hInstance, [editorPtr]()
					{
						return editorPtr->AssetReference;
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::Font:
			{
				auto value = ReadFieldAtOffset.operator()<AssetID<FontAsset>>();
				auto editor = std::make_unique<FontControl>(window, hInstance, _content, value, fieldName.data(), x, y);
				FontControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<AssetID<FontAsset>>>(window, hInstance, [editorPtr]()
					{
						return editorPtr->AssetReference;
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::Key:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				HWND hotkey = CreateWindowExA(
					0,
					HOTKEY_CLASSA,
					"",
					WS_CHILD | WS_VISIBLE,
					px,
					y,
					75,
					textboxHeight,
					window,
					nullptr,
					hInstance,
					nullptr
				);
				px += 80;

				auto key = static_cast<const Input::Key*>(valuePtr);
				SendMessageA(hotkey, HKM_SETRULES, HKCOMB_NONE, 0);
				SendMessageA(hotkey, HKM_SETHOTKEY, MAKEWORD(static_cast<BYTE>(*key), 0), 0);
				auto control = std::make_unique<FieldControl<Input::Key>>(window, hInstance, [hotkey]()
					{
						int value = static_cast<int>(SendMessageA(hotkey, HKM_GETHOTKEY, 0, 0));
						Input::Key key = static_cast<Input::Key>(LOBYTE(LOWORD(value)));
						if (key == Input::Key::None)
						{
							int modifier = HIBYTE(LOWORD(value));
							if (modifier == HOTKEYF_ALT) key = Input::Key::Alt;
							if (modifier == HOTKEYF_SHIFT) key = Input::Key::Shift;
						}
						return key;
					});
				control->AddWindow(label);
				control->AddWindow(hotkey);
				windows.emplace_back(std::move(control));

				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Enum:
			{
				int sx;
				createLabel(fieldName, sx);
				px += sx + 5;
				//TODO: Create a combo box with all enum types

				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Color:
			{
				int sx;
				Color color = ReadFieldAtOffset.operator()<Color>();

				HWND colorGroup = CreateWindowExA(
					0,
					"Button",
					fieldName.c_str(),
					BS_GROUPBOX | WS_CHILD | WS_VISIBLE,
					px,
					y,
					0,
					y + 5,
					window,
					nullptr,
					hInstance,
					nullptr
				);
				y += textboxHeight;
				px += 5;

				HWND alphaLabel = createLabel("Alpha", sx);
				px += sx;

				std::string alphaStr = std::to_string(color.A);
				HWND alphaEdit = createTextbox(alphaStr.c_str());
				px += 80;

				auto colorEditor = std::make_unique<ColorBox>(window, hInstance, px, y, 25, 25, color);
				ColorBox* colorEditorPtr = colorEditor.get();
				px += 30;
				setMax(inc_y, textboxHeight + 15);

				auto control = std::make_unique<FieldControl<Color>>(window, hInstance, [alphaEdit, colorEditorPtr]()
					{
						int length = GetWindowTextLengthA(alphaEdit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(alphaEdit, text.data(), length + 1);
						uint8_t alpha = static_cast<uint8_t>(std::stof(text));
						Color value = colorEditorPtr->GetColor();
						value.A = std::clamp(static_cast<float>(alpha), 0.0f, 1.0f);
						return value;
					});
				control->AddWindow(colorGroup);
				control->AddWindow(alphaLabel);
				control->AddWindow(alphaEdit);
				control->AddWindow(colorEditor->GetWindowHandle());
				control->AddControl(std::move(colorEditor));
				windows.emplace_back(std::move(control));

				SetWindowPos(colorGroup, nullptr, 0, 0, px - x, 30 + textboxHeight, SWP_NOMOVE);
				break;
			}
			case FieldRepresentationType::Skybox:
			{
				auto value = ReadFieldAtOffset.operator()<AssetID<SkyboxAsset>>();
				auto editor = std::make_unique<SkyboxControl>(window, hInstance, _content, value, fieldName.data(), x, y);
				SkyboxControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<AssetID<SkyboxAsset>>>(window, hInstance, [editorPtr]()
					{
						return editorPtr->AssetReference;
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::Sound:
			{
				auto value = ReadFieldAtOffset.operator()<AssetID<Sound>>();
				auto editor = std::make_unique<SoundControl>(window, hInstance, _content, value, fieldName.data(), x, y);
				SoundControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<AssetID<Sound>>>(window, hInstance, [editorPtr]()
					{
						return editorPtr->AssetReference;
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::Event:
			{
				const Event& value = ReadFieldAtOffset.operator()<Event>();
				auto editor = std::make_unique<EventControl>(window, hInstance, x, y, const_cast<Event*>(&value), objList);
				EventControl* editorPtr = editor.get();
				auto control = std::make_unique<FieldControl<Event>>(window, hInstance, [editorPtr]()
					{
						return Event(std::move(editorPtr->GetEvent()));
					});
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));

				setMax(inc_y, editorPtr->AccY() + 5 + textboxHeight);
				px = editorPtr->AccX() > 205 ? editorPtr->AccX() : 205;
				break;
			}
			case FieldRepresentationType::ObjectID:
			{
				int sx;
				HWND label = createLabel(fieldName, sx);
				px += sx + 5;

				auto value = ReadFieldAtOffset.operator()<size_t>();
				auto editor = std::make_unique<ObjectIDControl>(window, hInstance, px, y, 75, textboxHeight, std::to_string(value).c_str(), objList);
				ObjectIDControl* editorPtr = editor.get();
				HWND edit = static_cast<HWND>(*editorPtr);
				auto control = std::make_unique<FieldControl<size_t>>(window, hInstance, [edit]()
					{
						int length = GetWindowTextLengthA(edit);
						std::string text(static_cast<size_t>(length) + 1, '\0');
						GetWindowTextA(edit, text.data(), length + 1);
						return static_cast<size_t>(std::stoull(text));
					});
				control->AddWindow(label);
				control->AddWindow(edit);
				control->AddControl(std::move(editor));
				windows.emplace_back(std::move(control));
				px += 80 + editorPtr->AccX() - px;

				setMax(inc_y, textboxHeight + 5);
				break;
			}
			case FieldRepresentationType::Custom:
			{
				break;
			}
			default:
				break;
			}
		}

		if (currentGroup != nullptr)
		{
			SetWindowPos(currentGroup, nullptr, 0, 0, px - x, inc_y + textboxHeight + 5, SWP_NOMOVE);
			y += textboxHeight;
		}

		setMax(windowWidth, px + 20);
		_size.X = windowWidth;
		px = x;
		y += inc_y;
	}
	
	_size.Y = y;
}

int PropertyGrid::GetWidth() const noexcept
{
	return this->_size.X;
}

int PropertyGrid::GetHeight() const noexcept
{
	return this->_size.Y;
}

ReflectedObject* PropertyGrid::GetRefl() const noexcept
{
	return _refl;
}

IObject* PropertyGrid::GetEditedObject()
{
	int i = 0;
	for (auto field : *_refl)
	{
		int structSize = static_cast<int>(field->TypeSize());
		auto newStruct = std::make_unique<uint8_t[]>(structSize);
		int j = 0;

		if (_object == nullptr)
			_object = static_cast<IObject*>(_refl->CreateBlankObject());

		auto readControlValue = [&]<typename T>() -> T
		{
			if (i >= windows.size())
				throw std::logic_error("PropertyGrid has no control for a reflected field.");

			auto fieldControl = dynamic_cast<FieldControl<T>*>(windows[i++].get());
			if (fieldControl == nullptr)
				throw std::logic_error("PropertyGrid field control type does not match its reflected field.");
			return fieldControl->GetValue();
		};

		for (auto& repr : field->Representation())
		{
			switch (repr.Type)
			{
			case FieldRepresentationType::Boolean:
			{
				bool checked = readControlValue.operator()<bool>();
				memcpy_s(newStruct.get() + j, sizeof(bool), &checked, sizeof(bool));
				j += sizeof(bool);
				break;
			}
			case FieldRepresentationType::Integer:
			{
				int64_t value = readControlValue.operator()<int64_t>();
				switch (structSize / field->Representation().Count())
				{
					case sizeof(int8_t):
					{
						int8_t typedValue = static_cast<int8_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(int16_t):
					{
						int16_t typedValue = static_cast<int16_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(int32_t):
					{
						int32_t typedValue = static_cast<int32_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(int64_t):
					{
						memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
						j += sizeof(value);
						break;
					}
					default: throw std::logic_error("Unknown signed type");
				}
				break;
			}
			case FieldRepresentationType::Unsigned:
			{
				uint64_t value = readControlValue.operator()<uint64_t>();
				switch (structSize / field->Representation().Count())
				{
					case sizeof(uint8_t):
					{
						uint8_t typedValue = static_cast<uint8_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(uint16_t):
					{
						uint16_t typedValue = static_cast<uint16_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(uint32_t):
					{
						uint32_t typedValue = static_cast<uint32_t>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(uint64_t):
					{
						memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
						j += sizeof(value);
						break;
					}
					default: throw std::logic_error("Unknown unsigned type");
				}
				break;
			}
			case FieldRepresentationType::Float:
			{
				double value = readControlValue.operator()<double>();
				switch (structSize / field->Representation().Count())
				{
					case sizeof(float):
					{
						float typedValue = static_cast<float>(value);
						memcpy_s(newStruct.get() + j, sizeof(typedValue), &typedValue, sizeof(typedValue));
						j += sizeof(typedValue);
						break;
					}
					case sizeof(double):
					{
						memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
						j += sizeof(value);
						break;
					}
					default: throw std::logic_error("Unknown floating point type");
				}
				break;
			}
			case FieldRepresentationType::Quaternion:
			{
				Quaternion value = readControlValue.operator()<Quaternion>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::String:
			{
				std::string value = readControlValue.operator()<std::string>();
				std::string* dest = reinterpret_cast<std::string*>(newStruct.get() + j);
				new (dest) std::string(std::move(value));
				j += sizeof(std::string);
				break;
			}
			case FieldRepresentationType::Image:
			{
				auto value = readControlValue.operator()<AssetID<TextureAsset>>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Model:
			{
				auto value = readControlValue.operator()<AssetID<ModelAsset>>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Font:
			{
				auto value = readControlValue.operator()<AssetID<FontAsset>>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Key:
			{
				Input::Key value = readControlValue.operator()<Input::Key>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Enum:
			{
				break;
			}
			case FieldRepresentationType::Color:
			{
				Color value = readControlValue.operator()<Color>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Skybox:
			{
				auto value = readControlValue.operator()<AssetID<SkyboxAsset>>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Sound:
			{
				auto value = readControlValue.operator()<AssetID<Sound>>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Event:
			{
				Event value = readControlValue.operator()<Event>();
				new (newStruct.get() + j) Event(std::move(value));
				j += sizeof(Event);
				break;
			}
			case FieldRepresentationType::ObjectID:
			{
				size_t value = readControlValue.operator()<size_t>();
				memcpy_s(newStruct.get() + j, sizeof(value), &value, sizeof(value));
				j += sizeof(value);
				break;
			}
			case FieldRepresentationType::Custom:
			{
				break;
			}
			default:
				break;
			}
		}

		field->Set(_object, newStruct.get());
	}

	return _object;
}

void PropertyGrid::HandleClick(HWND clickedWindow)
{
	for (auto& control : windows)
		control->HandleClick(clickedWindow);
}