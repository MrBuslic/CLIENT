#ifndef FILTER_TEXT_HPP
#define FILTER_TEXT_HPP

#include <algorithm>
#include <iterator>
#include <vector>
#include <string>
#include <map>

#include <boost/tokenizer.hpp>
#include <boost/unordered_map.hpp>
#include <boost/assign.hpp>

#include "strtk.hpp"

typedef boost::unordered_multimap<std::string, std::vector<int> > FILTER_MAP;
typedef strtk::std_string::tokenizer<strtk::multiple_char_delimiter_predicate> tokenizer;

class Locker
{
public:
	explicit Locker(LPCRITICAL_SECTION section)
	{
		lk = section;
		EnterCriticalSection(lk);
	}
	~Locker()
	{
		LeaveCriticalSection(lk);
	}
private:
	LPCRITICAL_SECTION lk;
};

class FilterText
{
public:
	FilterText(const std::vector<std::string>& includes, const std::vector<std::string>& excludes) : cache(100), delim(",:; \"\'\n")
	{
		InitializeCriticalSection(&section);
		//Формируем словарь фильтров
		FormHashForVector(includes, hash_filters);
		FormHashForVector(excludes, excl_hash_filters);
	}
	FilterText() : cache(100), delim(",:; \"\'\n")
	{
		InitializeCriticalSection(&this->section);
	}
	~FilterText()
	{
		DeleteCriticalSection(&this->section);
	}
	bool operator () (const std::string& str) const
	{
		tokenizer::type tok(str, strtk::multiple_char_delimiter_predicate(delim));

		//Начинаем с первого слова
		cache.clear();

		int f = Compare(tok.begin(), tok.end(), hash_filters);
		if(f == 1)
			return true;

		int z = Compare(tok.begin(), tok.end(), excl_hash_filters);

		f = f < 0 ? false : f;
		z = z < 0 ? true  : z;

		return f || !z;
	}
	void addIncludeFilter(const std::string& str)
	{
		FormHash(&hash_filters, str);
	}
	void addExcludeFilter(const std::string& str)
	{
		FormHash(&excl_hash_filters, str);
	}
	void removeIncludeFilter(const std::string& str)
	{
		RemoveLeaf(hash_filters, str);
	}
	void removeExcludeFilter(const std::string& str)
	{
		RemoveLeaf(excl_hash_filters, str);
	}
private:
	bool FilterWithoutCache(std::pair<FILTER_MAP::const_iterator, FILTER_MAP::const_iterator> cur_flt, tokenizer::type::const_iterator& cur_word) const
	{
		for(;cur_flt.first != cur_flt.second; ++cur_flt.first)
		{
			//Ищем первое не совпадение второго и следующих слов фильтра со строкой начиная с текущего слова
			if(std::mismatch(cur_flt.first->second.begin(), cur_flt.first->second.end(), cur_word, 
									[](int a, const tokenizer::type::const_iterator::value_type& val)
									{
										return a == boost::hash_value(std::string(val.first,val.second));
									}).first == cur_flt.first->second.end())
				return false;
		}

		return true;
	}
	bool FilterWithCache(std::pair<FILTER_MAP::const_iterator, FILTER_MAP::const_iterator> cur_flt, tokenizer::type::const_iterator& cur_word) const
	{
		for(;cur_flt.first != cur_flt.second; ++cur_flt.first)
		{
			int dist = 0;
			std::vector<int>::const_iterator cur_flt_itr = cur_flt.first->second.begin();
			//Проверяем если хэши в кэше полностью совпадают, а в фильтре остались элементы, идем дальше по строке, заполняя кэш
			if(!cache.empty())
			{
				Locker(&this->section);
				auto mism = std::mismatch(cur_flt.first->second.begin(), cur_flt.first->second.end(), cache.begin(), std::equal_to<int>());
				//Если кэш полностью не пройден, фильтр не подходит
				if(mism.second != cache.end())
					break;
				//Дошли до конца фильтра - выходим
				if(mism.first == cur_flt.first->second.end())
					return false;

				dist = std::distance(mism.first, cur_flt.first->second.end());
				cur_flt_itr = mism.first;
			}


			std::vector<int>& cache_ptr = cache;
			//Ищем первое не совпадение второго и следующих слов фильтра со строкой начиная с текущего слова
			auto tmp_itr = cur_word;
			std::advance(tmp_itr, dist);

			if(std::mismatch(cur_flt_itr, cur_flt.first->second.end(), tmp_itr, 
									[&cache_ptr](int a, const tokenizer::type::const_iterator::value_type& val)->bool
									{
										auto b = boost::hash_value(std::string(val.first,val.second));
										cache_ptr.push_back(b);
										return a == b;
									}).first == cur_flt.first->second.end())
				return false;
		}
		return true;
	}
	void FormHashForVector(const std::vector<std::string>& filters, FILTER_MAP& h_filters)
	{
		std::for_each(filters.begin(), filters.end(), std::bind(&FilterText::FormHash, this, &h_filters, std::tr1::placeholders::_1));
	}

	void FormHash(FILTER_MAP* h_filters, const std::string& filter) const
	{
		tokenizer::type tok(filter, strtk::multiple_char_delimiter_predicate(delim));
		tokenizer::type::iterator itr = tok.begin();
		
		Locker(&this->section);
		FILTER_MAP::iterator hash_ref = h_filters->insert(FILTER_MAP::value_type(itr.as_string(), std::vector<int>()));

		std::transform(++itr, tok.end(), std::back_inserter(hash_ref->second), 
										[](const strtk::std_string::tokenizer<>::type::iterator::value_type& val)
										{
											return boost::hash_value(std::string(val.first,val.second));
										});
	}

	int Compare(tokenizer::type::iterator token, const tokenizer::type::const_iterator& end, FILTER_MAP& fh) const
	{
		if(fh.empty())
			return -1;

		while(token != end)
		{
			//Если на текущее слово не начинается фильтр, то уходим на следующее слово
			const auto cur_flt = fh.equal_range((token++).as_string());
			if(cur_flt.first == fh.end())
				continue;

			if(token == end)
				return !cur_flt.first->second.empty();

			if(cur_flt.first->second.empty())
				return false;

			return FilterWithCache(cur_flt, token);
		}

		return true;
	}

	void RemoveLeaf(FILTER_MAP& ht, const std::string& str)
	{
		tokenizer::type tok(str, strtk::multiple_char_delimiter_predicate(delim));
		tokenizer::type::iterator itr = tok.begin();

		const auto cur_flt = ht.equal_range((itr++).as_string());
		if(cur_flt.first == ht.end())
			return;

		FILTER_MAP tmp_tree;

		FormHash(&tmp_tree, itr.remaining());
		FILTER_MAP::mapped_type& str_vec = tmp_tree.begin()->second;

		auto res = std::find_if(cur_flt.first, cur_flt.second,	[&str_vec](const FILTER_MAP::value_type& vec)->bool
								{
									if(vec.second.empty())
										return str_vec.empty();

									if(str_vec.empty())
										return vec.second.empty();

									return std::mismatch(vec.second.begin(), vec.second.end(), str_vec.begin()).first != vec.second.end();
								});

		if(res != ht.end())
		{
			Locker(&this->section);
			ht.erase(res);
		}
	}
private:
	mutable FILTER_MAP hash_filters;
	mutable FILTER_MAP excl_hash_filters;

	mutable std::vector<int> cache;
	const std::string delim;
	mutable CRITICAL_SECTION section;
};
#endif
