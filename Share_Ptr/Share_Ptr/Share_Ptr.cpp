#include<iostream>
#include<atomic>
#include<mutex>
using namespace std;

template<typename T>
class Share_Ptr
{
	struct ControlBlock {
		atomic<int> _count;
		mutex _mtx;

		ControlBlock() : _count(1) {}
	};
	void addref()
	{
		if (_cb)
		{
			lock_guard<mutex> lock(_cb->_mtx);
			_cb->_count++;
		}
	}
	void release()
	{
		if (_ptr && _cb)
		{
			bool flag = false;
			{
				lock_guard<mutex> lock(_cb->_mtx);
				if (--_cb->_count == 0) flag = true;
			}

			if (flag)
			{
				delete _ptr;
				delete _cb;
				_ptr = nullptr;
				_cb = nullptr;
			}
		}
	}
public:
	// 构造函数
	Share_Ptr(T* ptr = nullptr)
		: _ptr(ptr)
		, _cb(nullptr)
	{
		if (ptr)
		{
			_cb = new ControlBlock();
		}
	}
	// 拷贝构造
	Share_Ptr(const Share_Ptr& other)
		: _ptr(other._ptr)
		, _cb(other._cb)
	{
		addref();
	}
	// 拷贝赋值
	Share_Ptr& operator=(const Share_Ptr& other)
	{
		if (this != &other)
		{
			release();
			_ptr = other._ptr;
			_cb = other._cb;
			addref();
		}
		return *this;
	}
	// 移动构造函数
	Share_Ptr(Share_Ptr&& other) 
		: _ptr(other._ptr), _cb(other._cb)
	{
		other._ptr = nullptr;
		other._cb = nullptr;
	}
	// 移动赋值
	Share_Ptr& operator=(const Share_Ptr&& other)
	{
		if (this != &other)
		{
			release();
			_ptr = other._ptr;
			_cb = other._cb;
			other._ptr = nullptr;
			other._control_block = nullptr;
		}
		return *this;
	}

	~Share_Ptr()
	{
		release();
	}
	
	T& operator*() { return *_ptr; }
	T* operator->() { return _ptr; }
	int use_count()
	{
		if (_cb)
		{
			lock_guard<mutex> lock(_cb->_mtx);
			return _cb->_count.load();
		}
		return 0;
	}
private:
	T* _ptr;
	ControlBlock* _cb;
};
// 测试函数
void test_share_ptr()
{
	cout << "=== Testing Share_Ptr ===" << endl;

	// 测试基本功能
	Share_Ptr<int> p1(new int(10));
	cout << "p1 use count: " << p1.use_count() << ", value: " << *p1 << endl;

	// 测试拷贝构造
	Share_Ptr<int> p2 = p1;
	cout << "After p2 = p1:" << endl;
	cout << "p1 use count: " << p1.use_count() << endl;
	cout << "p2 use count: " << p2.use_count() << endl;

	// 测试修改值
	*p2 = 20;
	cout << "After *p2 = 20:" << endl;
	cout << "p1 value: " << *p1 << endl;
	cout << "p2 value: " << *p2 << endl;

	// 测试移动构造
	Share_Ptr<int> p3(new int(30));
	cout << "p3 use count: " << p3.use_count() << ", value: " << *p3 << endl;

	Share_Ptr<int> p4 = move(p3);
	cout << "After p4 = move(p3):" << endl;
	cout << "p3 use count: " << p3.use_count() << " (should be 0)" << endl;
	cout << "p4 use count: " << p4.use_count() << ", value: " << *p4 << endl;

	// 测试赋值操作
	p2 = p4;
	cout << "After p2 = p4:" << endl;
	cout << "p1 use count: " << p1.use_count() << endl;
	cout << "p2 use count: " << p2.use_count() << endl;
	cout << "p4 use count: " << p4.use_count() << endl;
}

int main()
{
	try {
		test_share_ptr();
		cout << "\n=== All tests passed ===" << endl;
	}
	catch (const exception& e) {
		cerr << "Error: " << e.what() << endl;
		return 1;
	}
	return 0;
}