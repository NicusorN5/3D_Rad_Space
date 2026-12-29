#pragma once
#include "IControl.hpp"
#include <Engine3DRadSpace/Reflection/ReflectedField.hpp>
#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace CollectionControlDetails
{
	template<typename T>
	struct Traits
	{
		static constexpr bool IsSupported = false;
	};

	template<typename T, typename Allocator>
	struct Traits<std::vector<T, Allocator>>
	{
		using ElementType = T;
		static constexpr bool IsSupported = true;
		static constexpr bool IsResizable = true;
	};

	template<typename T, size_t N>
	struct Traits<std::array<T, N>>
	{
		using ElementType = T;
		static constexpr bool IsSupported = true;
		static constexpr bool IsResizable = false;
	};
}

/// <summary>
/// Win32 editor control for reflected vectors and fixed-size arrays.
/// </summary>
template<typename TCollection>
class CollectionControl : public IControl
{
	using CollectionTraits = CollectionControlDetails::Traits<TCollection>;

	static_assert(CollectionTraits::IsSupported, "CollectionControl supports std::vector and std::array only.");

public:
	using ElementType = typename CollectionTraits::ElementType;
	using ReflectedFieldType = Engine3DRadSpace::Reflection::ReflectedField<TCollection>;

	struct ElementEditor
	{
		std::unique_ptr<IControl> Control;
		std::function<void(ElementType&)> ReadValue;
	};

	using ElementEditorFactory = std::function<ElementEditor(
		HWND owner,
		HINSTANCE instance,
		int x,
		int y,
		int width,
		int height,
		size_t index,
		ElementType& value
	)>;

private:
	struct ElementRow
	{
		HWND removeButton = nullptr;
		ElementEditor editor;
	};

	const ReflectedFieldType* _field;
	void* _object;
	TCollection _value;
	ElementEditorFactory _makeElementEditor;
	std::vector<ElementRow> _rows;
	HWND _addButton = nullptr;
	int _x;
	int _y;
	int _width;
	int _rowHeight;

	void RebuildRows();
	void ReadElementValues();
	void CommitValue();

public:
	CollectionControl(
		HWND owner,
		HINSTANCE hInstance,
		int x,
		int y,
		int width,
		int rowHeight,
		const ReflectedFieldType& field,
		void* object,
		ElementEditorFactory makeElementEditor
	);

	CollectionControl(const CollectionControl&) = delete;
	CollectionControl(CollectionControl&&) = delete;
	CollectionControl& operator=(const CollectionControl&) = delete;
	CollectionControl& operator=(CollectionControl&&) = delete;

	/// <summary>
	/// Reads the current child-editor values and returns the collection value.
	/// </summary>
	const TCollection& GetEditedValue();

	/// <summary>
	/// Dispatches child-control events and handles vector add/remove actions.
	/// </summary>
	void HandleClick(HWND clickedWindow) override;

	/// <summary>
	/// Reports whether this collection permits adding and removing elements.
	/// </summary>
	static constexpr bool IsResizable() noexcept
	{
		return CollectionTraits::IsResizable;
	}

	~CollectionControl() override = default;
};
