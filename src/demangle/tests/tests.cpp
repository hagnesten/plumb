#include "demangle/tests/tests.h"
#include "demangle/demangle/demangle.h"
#include "base/list/list.h"

const demangle::test_case demangle::test_cases [ ] = {
	{ "_ZN9__gnu_cxx10__mt_allocIcNS_20__common_pool_policyINS_6__poolELb1EEEEC1ERKS4_", "__gnu_cxx::__mt_alloc<char, __gnu_cxx::__common_pool_policy<__gnu_cxx::__pool, true>>::__mt_alloc(__gnu_cxx::__mt_alloc<char, __gnu_cxx::__common_pool_policy<__gnu_cxx::__pool, true>> const&)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx10__mt_allocIcNS_20__common_pool_policyINS_6__poolELb1EEEEC2ERKS4_", "__gnu_cxx::__mt_alloc<char, __gnu_cxx::__common_pool_policy<__gnu_cxx::__pool, true>>::__mt_alloc(__gnu_cxx::__mt_alloc<char, __gnu_cxx::__common_pool_policy<__gnu_cxx::__pool, true>> const&)", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv115__forced_unwindD0Ev", "__cxxabiv1::__forced_unwind::~__forced_unwind()", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv115__forced_unwindD1Ev", "__cxxabiv1::__forced_unwind::~__forced_unwind()", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv115__forced_unwindD2Ev", "__cxxabiv1::__forced_unwind::~__forced_unwind()", demangle::TEST_FULL },
	{ "_ZTVN10__cxxabiv115__forced_unwindE", "vtable for __cxxabiv1::__forced_unwind", demangle::TEST_FULL },
	{ "_ZTIDF128_", "typeinfo for _Float128", demangle::TEST_FULL },
	{ "_ZTSDF128_", "typeinfo name for _Float128", demangle::TEST_FULL },
	{ "_ZTTNSt7__cxx1118basic_stringstreamIcSt11char_traitsIcESaIcEEE", "VTT for std::__cxx11::basic_stringstream<char, std::char_traits<char>, std::allocator<char>>", demangle::TEST_FULL },
	{ "_ZThn16_NSdD0Ev", "non-virtual thunk to std::basic_iostream<char, std::char_traits<char>>::~basic_iostream()", demangle::TEST_FULL },
	{ "_ZTv0_n24_NSdD0Ev", "virtual thunk to std::basic_iostream<char, std::char_traits<char>>::~basic_iostream()", demangle::TEST_FULL },
	{ "_ZTcv0_n40_v0_n48_NK2ns4join5cloneEv", "covariant return thunk to ns::join::clone() const", demangle::TEST_FULL },
	{ "_ZGVN9__gnu_cxx16bitmap_allocatorIcE13_S_mem_blocksE", "guard variable for __gnu_cxx::bitmap_allocator<char>::_S_mem_blocks", demangle::TEST_FULL },
	{ "_ZGR8ref_temp_", "reference temporary for ref_temp", demangle::TEST_FULL },
	{ "_ZTW8tl_thing", "thread-local wrapper routine for tl_thing", demangle::TEST_FULL },
	{ "_ZTCNSt7__cxx1118basic_stringstreamIcSt11char_traitsIcESaIcEEE0_Sd", "construction vtable for std::iostream-in-std::__cxx11::basic_stringstream<char, std::char_traits<char>, std::allocator<char>>", demangle::TEST_FULL },
	{ "_ZZNSt9once_flag18_Prepare_executionC4IZSt9call_onceIMSt6threadFvvEJPS3_EEvRS_OT_DpOT0_EUlvE_EERS8_ENUlvE_4_FUNEv", "std::once_flag::_Prepare_execution::_Prepare_execution<void std::call_once<void (std::thread::*)(), std::thread*>(std::once_flag&, void (std::thread::*&&)(), std::thread*&&)::'lambda'()>(void (std::thread::*&)())::'lambda'()::_FUN()", demangle::TEST_FULL },
	{ "_ZZZ7lambdasvENK3$_6clEvENKUlvE_clEv", "lambdas()::$_6::operator()() const::'lambda'()::operator()() const", demangle::TEST_FULL },
	{ "_ZN2ns11take_holderEPNS_6holderUt_ENS0_Ut0_E", "ns::take_holder(ns::holder::'unnamed'*, ns::holder::'unnamed0')", demangle::TEST_FULL },
	{ "_ZNKSt3_V214error_category10_M_messageB5cxx11Ei", "std::_V2::error_category::_M_message[abi:cxx11](int) const", demangle::TEST_FULL },
	{ "_ZNKSt6locale4nameB5cxx11Ev", "std::locale::name[abi:cxx11]() const", demangle::TEST_FULL },
	{ "_ZZN9__gnu_cxx13__common_poolINS_6__poolELb1EE11_S_get_poolEvE7_S_pool", "__gnu_cxx::__common_pool<__gnu_cxx::__pool, true>::_S_get_pool()::_S_pool", demangle::TEST_FULL },
	{ "_ZGVNSt10moneypunctIcLb0EE2idE", "guard variable for std::moneypunct<char, false>::id", demangle::TEST_FULL },
	{ "_ZN11__gnu_debug19_Safe_iterator_base12_M_get_mutexEv", "__gnu_debug::_Safe_iterator_base::_M_get_mutex()", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx19__function_requiresINS_28_RandomAccessIteratorConceptINS_17__normal_iteratorIPKcSsEEEEEEvv", "void __gnu_cxx::__function_requires<__gnu_cxx::_RandomAccessIteratorConcept<__gnu_cxx::__normal_iterator<char const*, std::string>>>()", demangle::TEST_FULL },
	{ "_ZNKSi6gcountEv", "std::istream::gcount() const", demangle::TEST_FULL },
	{ "_ZNKSo6sentrycvbEv", "std::ostream::sentry::operator bool() const", demangle::TEST_FULL },
	{ "_ZNSd4swapERSd", "std::iostream::swap(std::iostream&)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx19__function_requiresINS_28_RandomAccessIteratorConceptINS_17__normal_iteratorIPKwSbIwSt11char_traitsIwESaIwEEEEEEEEvv", "void __gnu_cxx::__function_requires<__gnu_cxx::_RandomAccessIteratorConcept<__gnu_cxx::__normal_iterator<wchar_t const*, std::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t>>>>>()", demangle::TEST_FULL },
	{ "_ZGVN9__gnu_cxx16bitmap_allocatorIcE15_S_last_requestE", "guard variable for __gnu_cxx::bitmap_allocator<char>::_S_last_request", demangle::TEST_FULL },
	{ "_ZN11__gnu_debug19_Safe_sequence_base7_M_swapERS0_", "__gnu_debug::_Safe_sequence_base::_M_swap(__gnu_debug::_Safe_sequence_base&)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx26__aux_require_boolean_exprIbEEvRKT_", "void __gnu_cxx::__aux_require_boolean_expr<bool>(bool const&)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx8__detail13__lower_boundIPPyyNS_9free_list19_LT_pointer_compareEEET_S6_S6_RKT0_T1_", "unsigned long long** __gnu_cxx::__detail::__lower_bound<unsigned long long**, unsigned long long, __gnu_cxx::free_list::_LT_pointer_compare>(unsigned long long**, unsigned long long**, unsigned long long const&, __gnu_cxx::free_list::_LT_pointer_compare)", demangle::TEST_FULL },
	{ "_ZNSt6vectorINSt3pmr15__pool_resource9_BigBlockENS0_21polymorphic_allocatorIS2_EEE17_M_realloc_appendIJRyS7_EEEvDpOT_", "void std::vector<std::pmr::__pool_resource::_BigBlock, std::pmr::polymorphic_allocator<std::pmr::__pool_resource::_BigBlock>>::_M_realloc_append<unsigned long long&, unsigned long long&>(unsigned long long&, unsigned long long&)", demangle::TEST_FULL },
	{ "_Z5arrowIP1SEDtptfp_1xET_", "decltype(fp->x) arrow<S*>(S*)", demangle::TEST_FULL },
	{ "_ZStssIwSt11char_traitsIwEEDTcl21__char_traits_cmp_catIT0_ELi0EEESt17basic_string_viewIT_S2_ENSt15__type_identityIS6_E4typeE", "decltype(__char_traits_cmp_cat<std::char_traits<wchar_t>>(0)) std::operator<=><wchar_t, std::char_traits<wchar_t>>(std::basic_string_view<wchar_t, std::char_traits<wchar_t>>, std::__type_identity<std::basic_string_view<wchar_t, std::char_traits<wchar_t>>>::type)", demangle::TEST_FULL },
	{ "_ZSt10from_charsIiLi0EESt17from_chars_resultPKcS2_RT_i", "std::from_chars_result std::from_chars<int, 0>(char const*, char const*, int&, int)", demangle::TEST_FULL },
	{ "_ZGVNSt10moneypunctIcLb1EE2idE", "guard variable for std::moneypunct<char, true>::id", demangle::TEST_FULL },
	{ "_ZNSt18codecvt_utf8_utf16IwLm1114111ELSt12codecvt_mode0EED0Ev", "std::codecvt_utf8_utf16<wchar_t, 1114111ul, (std::codecvt_mode)0>::~codecvt_utf8_utf16()", demangle::TEST_FULL },
	{ "_ZNK10__cxxabiv117__class_type_info10__do_catchEPKSt9type_infoPPvj", "__cxxabiv1::__class_type_info::__do_catch(std::type_info const*, void**, unsigned int) const", demangle::TEST_FULL },
	{ "_ZNV2ns3opscvPKcEv", "ns::ops::operator char const*() volatile", demangle::TEST_FULL },
	{ "_ZNOSt7__cxx1115basic_stringbufIcSt11char_traitsIcESaIcEE3strEv", "std::__cxx11::basic_stringbuf<char, std::char_traits<char>, std::allocator<char>>::str() &&", demangle::TEST_FULL },
	{ "_ZNR2ns3opsclEv", "ns::ops::operator()() &", demangle::TEST_FULL },
	{ "_ZGVZN9__gnu_cxx9free_list12_M_get_mutexEvE8_S_mutex", "guard variable for __gnu_cxx::free_list::_M_get_mutex()::_S_mutex", demangle::TEST_FULL },
	{ "_Z14arrays_of_ptrsRA2_PiRPA2_iRA2_KPA3_i", "arrays_of_ptrs(int* (&) [2], int (*&) [2], int (* const (&) [2]) [3])", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv111__terminateEPFvvE", "__cxxabiv1::__terminate(void (*)())", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv112__unexpectedEPFvvE", "__cxxabiv1::__unexpected(void (*)())", demangle::TEST_FULL },
	{ "_ZNSt6ranges8__detail10_Comp_projINS_4lessEMNSt6chrono14time_zone_linkEKDoFSt17basic_string_viewIcSt11char_traitsIcEEvEEclIRS4_SD_EEbOT_OT0_", "bool std::ranges::__detail::_Comp_proj<std::ranges::less, std::basic_string_view<char, std::char_traits<char>> (std::chrono::time_zone_link::*)() const noexcept>::operator()<std::chrono::time_zone_link&, std::chrono::time_zone_link&>(std::chrono::time_zone_link&, std::chrono::time_zone_link&)", demangle::TEST_FULL },
	{ "_ZNSolsEDn", "std::ostream::operator<<(std::nullptr_t)", demangle::TEST_FULL },
	{ "_ZNKSbIwSt11char_traitsIwESaIwEEcvSt17basic_string_viewIwS0_EEv", "std::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t>>::operator std::basic_string_view<wchar_t, std::char_traits<wchar_t>>() const", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx18stdio_sync_filebufIcSt11char_traitsIcEEaSEOS3_", "__gnu_cxx::stdio_sync_filebuf<char, std::char_traits<char>>::operator=(__gnu_cxx::stdio_sync_filebuf<char, std::char_traits<char>>&&)", demangle::TEST_FULL },
	{ "_ZNKSt10filesystem4path5_List13_Impl_deleterclEPNS1_5_ImplE", "std::filesystem::path::_List::_Impl_deleter::operator()(std::filesystem::path::_List::_Impl*) const", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv117__class_type_infoD0Ev", "__cxxabiv1::__class_type_info::~__class_type_info()", demangle::TEST_FULL },
	{ "_ZNK9__gnu_cxx8__detail13__mini_vectorIPyEixEy", "__gnu_cxx::__detail::__mini_vector<unsigned long long*>::operator[](unsigned long long) const", demangle::TEST_FULL },
	{ "_ZTIN10__cxxabiv115__forced_unwindE", "typeinfo for __cxxabiv1::__forced_unwind", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv119__terminate_handlerE", "__cxxabiv1::__terminate_handler", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv120__unexpected_handlerE", "__cxxabiv1::__unexpected_handler", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv123__fundamental_type_infoD0Ev", "__cxxabiv1::__fundamental_type_info::~__fundamental_type_info()", demangle::TEST_FULL },
	{ "_ZGVN9__gnu_cxx16bitmap_allocatorIwE15_S_last_requestE", "guard variable for __gnu_cxx::bitmap_allocator<wchar_t>::_S_last_request", demangle::TEST_FULL },
	{ "_ZNK10__cxxabiv117__class_type_info11__do_upcastEPKS0_PKvRNS0_15__upcast_resultE", "__cxxabiv1::__class_type_info::__do_upcast(__cxxabiv1::__class_type_info const*, void const*, __cxxabiv1::__class_type_info::__upcast_result&) const", demangle::TEST_FULL },
	{ "_ZGVNSt7__cxx118messagesIcE2idE", "guard variable for std::__cxx11::messages<char>::id", demangle::TEST_FULL },
	{ "_ZGVZN9__gnu_cxx9free_list16_M_get_free_listEvE12_S_free_list", "guard variable for __gnu_cxx::free_list::_M_get_free_list()::_S_free_list", demangle::TEST_FULL },
	{ "_Z2gtIiEDTgtfp_Li1EET_", "decltype(fp > 1) gt<int>(int)", demangle::TEST_FULL },
	{ "_Z8count_ofIJiiiEEDTsZT_EDpT_", "decltype(sizeof...(int, int, int)) count_of<int, int, int>(int, int, int)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx17__pool_alloc_base11_S_end_freeE", "__gnu_cxx::__pool_alloc_base::_S_end_free", demangle::TEST_FULL },
	{ "_ZN11__gnu_debug19_Safe_iterator_base16_M_attach_singleEPKNS_19_Safe_sequence_baseEb", "__gnu_debug::_Safe_iterator_base::_M_attach_single(__gnu_debug::_Safe_sequence_base const*, bool)", demangle::TEST_FULL },
	{ "_ZNK11__gnu_debug16_Error_formatter10_Parameter20_M_print_descriptionEPKS0_", "__gnu_debug::_Error_formatter::_Parameter::_M_print_description(__gnu_debug::_Error_formatter const*) const", demangle::TEST_FULL },
	{ "_ZNKSi6sentrycvbEv", "std::istream::sentry::operator bool() const", demangle::TEST_FULL },
	{ "_ZNK10__cxxabiv117__class_type_info20__do_find_public_srcExPKvPKS0_S2_", "__cxxabiv1::__class_type_info::__do_find_public_src(long long, void const*, __cxxabiv1::__class_type_info const*, void const*) const", demangle::TEST_FULL },
	{ "_ZN14__gnu_parallel9_Settings3getEv", "__gnu_parallel::_Settings::get()", demangle::TEST_FULL },
	{ "_ZNKSt15basic_streambufIcSt11char_traitsIcEE6getlocEv", "std::basic_streambuf<char, std::char_traits<char>>::getloc() const", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx13stdio_filebufIcSt11char_traitsIcEE2fdEv", "__gnu_cxx::stdio_filebuf<char, std::char_traits<char>>::fd()", demangle::TEST_FULL },
	{ "_ZNSt6vectorISt4pairINSt6chrono8sys_infoESt17basic_string_viewIcSt11char_traitsIcEEESaIS7_EE17_M_realloc_appendIJRS2_RS6_EEEvDpOT_", "void std::vector<std::pair<std::chrono::sys_info, std::basic_string_view<char, std::char_traits<char>>>, std::allocator<std::pair<std::chrono::sys_info, std::basic_string_view<char, std::char_traits<char>>>>>::_M_realloc_append<std::chrono::sys_info&, std::basic_string_view<char, std::char_traits<char>>&>(std::chrono::sys_info&, std::basic_string_view<char, std::char_traits<char>>&)", demangle::TEST_FULL },
	{ "_ZN15variadic_holderIiJEE1fIJlsEEEviDpT_", "void variadic_holder<int>::f<long, short>(int, long, short)", demangle::TEST_FULL },
	{ "_ZNSbIwSt11char_traitsIwESaIwEEC1EvQ26is_default_constructible_vIT1_E", "std::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t>>::basic_string() requires is_default_constructible_v<T1>", demangle::TEST_FULL },
	{ "_ZZ10structuredvEDC2sx2syE", "structured()::[sx, sy]", demangle::TEST_FULL },
	{ "_ZSt11_Hash_bytesPKvyy", "std::_Hash_bytes(void const*, unsigned long long, unsigned long long)", demangle::TEST_FULL },
	{ "_ZNSt10filesystem4path10_S_convertIcEEDaPKT_S4_", "auto std::filesystem::path::_S_convert<char>(char const*, char const*)", demangle::TEST_FULL },
	{ "_ZNKSt19__codecvt_utf8_baseIDsE10do_unshiftERiPcS2_RS2_", "std::__codecvt_utf8_base<char16_t>::do_unshift(int&, char*, char*, char*&) const", demangle::TEST_FULL },
	{ "_ZNKSt10filesystem28recursive_directory_iterator10_Dir_stack12current_pathEv", "std::filesystem::recursive_directory_iterator::_Dir_stack::current_path() const", demangle::TEST_FULL },
	{ "_ZNKSt7codecvtIDiDuiE10do_unshiftERiPDuS2_RS2_", "std::codecvt<char32_t, char8_t, int>::do_unshift(int&, char8_t*, char8_t*, char8_t*&) const", demangle::TEST_FULL },
	{ "_ZN2ns12_GLOBAL__N_16hidden1fEv", "ns::(anonymous namespace)::hidden::f()", demangle::TEST_FULL },
	{ "_ZSt16__convert_from_vRKPiPciPKcz", "std::__convert_from_v(int* const&, char*, int, char const*, ...)", demangle::TEST_FULL },
	{ "_ZNKSt10bad_typeid4whatEv", "std::bad_typeid::what() const", demangle::TEST_FULL },
	{ "_ZN3arrIS_IcLi2EELi3EEixEi", "arr<arr<char, 2>, 3>::operator[](int)", demangle::TEST_FULL },
	{ "_ZNKSt6chrono9time_zone15_M_get_sys_infoENS_10time_pointINS_3_V212system_clockENS_8durationIxSt5ratioILx1ELx1EEEEEE", "std::chrono::time_zone::_M_get_sys_info(std::chrono::time_point<std::chrono::_V2::system_clock, std::chrono::duration<long long, std::ratio<1ll, 1ll>>>) const", demangle::TEST_FULL },
	{ "_ZNSt8__format15__do_vformat_toIcLj1EEENS_10_Sink_iterIT_EES3_St17basic_string_viewIS2_St11char_traitsIS2_EERSt20basic_format_contextIS3_S2_E", "std::__format::_Sink_iter<char> std::__format::__do_vformat_to<char, 1u>(std::__format::_Sink_iter<char>, std::basic_string_view<char, std::char_traits<char>>, std::basic_format_context<std::__format::_Sink_iter<char>, char>&)", demangle::TEST_FULL },
	{ "_Z2mkIiEDTnw_T_pifp_EES0_", "decltype(new int(fp)) mk<int>(int)", demangle::TEST_FULL },
	{ "_Z6bracesIiEDTtlT_fp_EES0_", "decltype(int{fp}) braces<int>(int)", demangle::TEST_FULL },
	{ "_Z2szI1SEDTplplszfp_stT_atS1_ES1_", "decltype(sizeof (fp) + sizeof (S) + alignof (S)) sz<S>(S)", demangle::TEST_FULL },
	{ "_Z11constrainedITk5smalliEvT_", "void constrained<int>(int)", demangle::TEST_FULL },
	{ "_Z4noexIiEDTnxplfp_fp_ET_", "decltype(noexcept (fp + fp)) noex<int>(int)", demangle::TEST_FULL },
	{ "_ZNKSt5ctypeIwE5do_isEtw", "std::ctype<wchar_t>::do_is(unsigned short, wchar_t) const", demangle::TEST_FULL },
	{ "_ZGIW3stdW6compat", "initializer for module std.compat", demangle::TEST_FULL },
	{ "_ZGVNSt11__timepunctIcE2idE", "guard variable for std::__timepunct<char>::id", demangle::TEST_FULL },
	{ "_ZGIW3std", "initializer for module std", demangle::TEST_FULL },
	{ "_Z7typeidxI1SEDTszcldtfp_3getIiEEET_", "decltype(sizeof (fp.get<int>())) typeidx<S>(S)", demangle::TEST_FULL },
	{ "_ZN9__gnu_cxx12__pool_allocIcE12_S_force_newE", "__gnu_cxx::__pool_alloc<char>::_S_force_new", demangle::TEST_FULL },
	{ "_ZN10__cxxabiv119__foreign_exceptionD0Ev", "__cxxabiv1::__foreign_exception::~__foreign_exception()", demangle::TEST_FULL },
	{ "_ZNKSbIwSt11char_traitsIwESaIwEE9ends_withEPKw", "std::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t>>::ends_with(wchar_t const*) const", demangle::TEST_FULL },
	{ "??0?$basic_string@DU?$char_traits@D@std@@U?$allocator@D@2@@std@@QEAA@XZ", "public: __cdecl std::basic_string<char, struct std::char_traits<char>, struct std::allocator<char>>::basic_string<char, struct std::char_traits<char>, struct std::allocator<char>>(void)", demangle::TEST_FULL },
	{ "??1?$pair@HU?$basic_string@DU?$char_traits@D@std@@U?$allocator@D@2@@std@@@std@@QEAA@XZ", "public: __cdecl std::pair<int, struct std::basic_string<char, struct std::char_traits<char>, struct std::allocator<char>>>::~pair<int, struct std::basic_string<char, struct std::char_traits<char>, struct std::allocator<char>>>(void)", demangle::TEST_FULL },
	{ "??_7exception@std@@6B@", "const std::exception::`vftable'", demangle::TEST_FULL },
	{ "??_8?$basic_ostream@_WU?$char_traits@_W@std@@@std@@7B@", "const std::basic_ostream<wchar_t, struct std::char_traits<wchar_t>>::`vbtable'", demangle::TEST_FULL },
	{ "??_R0?AVexception@std@@@8", "class std::exception `RTTI Type Descriptor'", demangle::TEST_FULL },
	{ "??_R1A@?0A@EA@exception@std@@8", "std::exception::`RTTI Base Class Descriptor at (0, -1, 0, 64)'", demangle::TEST_FULL },
	{ "??_R2exception@std@@8", "std::exception::`RTTI Base Class Array'", demangle::TEST_FULL },
	{ "??_R3exception@std@@8", "std::exception::`RTTI Class Hierarchy Descriptor'", demangle::TEST_FULL },
	{ "??_R4exception@std@@6B@", "const std::exception::`RTTI Complete Object Locator'", demangle::TEST_FULL },
	{ "??_C@_0M@IJPHIAAL@DebugCreate@", "\"DebugCreate\"...", demangle::TEST_FULL },
	{ "??_C@_1CM@BFAMBNFD@?$AA?$CB?$AAx?$AA?9?$AAs?$AAy?$AAs?$AA?9?$AAd?$AAe?$AAf?$AAa?$AAu?$AAl?$AAt?$AA?9@", "L\"!x-sys-default-\"", demangle::TEST_FULL },
	{ "??_Eexception@std@@UEAAPEAXI@Z", "public: virtual void * __cdecl std::exception::`vector deleting dtor'(unsigned int)", demangle::TEST_FULL },
	{ "??_G?$__crt_unique_heap_ptr@_WU__crt_internal_free_policy@@@@QEAAPEAXI@Z", "public: void * __cdecl __crt_unique_heap_ptr<wchar_t, struct __crt_internal_free_policy>::`scalar deleting dtor'(unsigned int)", demangle::TEST_FULL },
	{ "??_D?$basic_ostream@_WU?$char_traits@_W@std@@@std@@QEAAXXZ", "public: void __cdecl std::basic_ostream<wchar_t, struct std::char_traits<wchar_t>>::`vbase dtor'(void)", demangle::TEST_FULL },
	{ "??_Uops@ns@@SAPEAX_K@Z", "public: static void * __cdecl ns::ops::operator new[](unsigned __int64)", demangle::TEST_FULL },
	{ "??_Vops@ns@@SAXPEAX@Z", "public: static void __cdecl ns::ops::operator delete[](void *)", demangle::TEST_FULL },
	{ "??__Einitlocks@std@@YAXXZ", "void __cdecl `dynamic initializer for 'std::initlocks''(void)", demangle::TEST_FULL },
	{ "??__Finitlocks@std@@YAXXZ", "void __cdecl `dynamic atexit destructor for 'std::initlocks''(void)", demangle::TEST_FULL },
	{ "??_9_Concurrent_queue_base_v4@details@Concurrency@@$B7AA", "[thunk]: __cdecl Concurrency::details::_Concurrent_queue_base_v4::`vcall'{8, {flat}}", demangle::TEST_FULL },
	{ "??$?BH@ops@ns@@QEBAPEAHXZ", "public: int * __cdecl ns::ops::operator<int> int *(void) const", demangle::TEST_FULL },
	{ "??2ops@ns@@SAPEAX_K@Z", "public: static void * __cdecl ns::ops::operator new(unsigned __int64)", demangle::TEST_FULL },
	{ "??3ops@ns@@SAXPEAX@Z", "public: static void __cdecl ns::ops::operator delete(void *)", demangle::TEST_FULL },
	{ "??4ops@ns@@QEAAAEAU01@AEBU01@@Z", "public: struct ns::ops & __cdecl ns::ops::operator=(struct ns::ops const &)", demangle::TEST_FULL },
	{ "??8ops@ns@@QEBA_NAEBU01@@Z", "public: bool __cdecl ns::ops::operator==(struct ns::ops const &) const", demangle::TEST_FULL },
	{ "??9HardwareAffinity@details@Concurrency@@QEAA_NAEBU012@@Z", "public: bool __cdecl Concurrency::details::HardwareAffinity::operator!=(struct Concurrency::details::HardwareAffinity const &)", demangle::TEST_FULL },
	{ "??A?$arr@H$03@@QEAAAEAHH@Z", "public: int & __cdecl arr<int, 4>::operator[](int)", demangle::TEST_FULL },
	{ "??Bops@ns@@QEBAHXZ", "public: int __cdecl ns::ops::operator int(void) const", demangle::TEST_FULL },
	{ "??Cops@ns@@QEAAPEAU01@XZ", "public: struct ns::ops * __cdecl ns::ops::operator->(void)", demangle::TEST_FULL },
	{ "??Dops@ns@@QEBAHXZ", "public: int __cdecl ns::ops::operator*(void) const", demangle::TEST_FULL },
	{ "??Eops@ns@@QEAAAEAU01@XZ", "public: struct ns::ops & __cdecl ns::ops::operator++(void)", demangle::TEST_FULL },
	{ "??Gops@ns@@QEBA?AU01@XZ", "public: struct ns::ops __cdecl ns::ops::operator-(void) const", demangle::TEST_FULL },
	{ "??Hops@ns@@QEBA?AU01@H@Z", "public: struct ns::ops __cdecl ns::ops::operator+(int) const", demangle::TEST_FULL },
	{ "??Mops@ns@@QEBA_NAEBU01@@Z", "public: bool __cdecl ns::ops::operator<(struct ns::ops const &) const", demangle::TEST_FULL },
	{ "??R<lambda_1>@lambda_var@@QEBA?A?<auto>@@H@Z", "public: <auto> __cdecl lambda_var::<lambda_1>::operator()(int) const", demangle::TEST_FULL },
	{ "??Yops@ns@@QEAAAEAU01@H@Z", "public: struct ns::ops & __cdecl ns::ops::operator+=(int)", demangle::TEST_FULL },
	{ "??__Mops@ns@@QEBA?A?<auto>@@AEBU01@@Z", "public: <auto> __cdecl ns::ops::operator<=>(struct ns::ops const &) const", demangle::TEST_FULL },
	{ "??__K_km@ns@@YA_K_K@Z", "unsigned __int64 __cdecl ns::operator \"\"_km(unsigned __int64)", demangle::TEST_FULL },
	{ "?f@hidden@?A0xE7316D04@ns@@QEAAXXZ", "public: void __cdecl ns::`anonymous namespace'::hidden::f(void)", demangle::TEST_FULL },
	{ "??A?$arr@U?$arr@D$01@@$02@@QEAAAEAU?$arr@D$01@@H@Z", "public: struct arr<char, 2> & __cdecl arr<struct arr<char, 2>, 3>::operator[](int)", demangle::TEST_FULL },
	{ "?lambda_var@@3V<lambda_1>@0@A", "class lambda_var::<lambda_1> lambda_var", demangle::TEST_FULL },
	{ "?value@?$static_member@H@@2HA", "public: static int static_member<int>::value", demangle::TEST_FULL },
	{ "?_Min@_Minmax_traits_1_sse@?A0x8417fefe@@SA?AT__m128i@@T3@0T3@@Z", "public: static union __m128i __cdecl `anonymous namespace'::_Minmax_traits_1_sse::_Min(union __m128i, union __m128i, union __m128i)", demangle::TEST_FULL },
	{ "?s_bucketSize@?$ThreadProxyFactory@VFreeThreadProxy@details@Concurrency@@@details@Concurrency@@1HA", "protected: static int Concurrency::details::ThreadProxyFactory<class Concurrency::details::FreeThreadProxy>::s_bucketSize", demangle::TEST_FULL },
	{ "?st@?1???$templated_lambda@H@@YAXH@Z@4HA", "int `void __cdecl templated_lambda<int>(int)'::`2'::st", demangle::TEST_FULL },
	{ "?instantiate@@YAXXZ", "void __cdecl instantiate(void)", demangle::TEST_FULL },
	{ "?f@?$neg_t@$0?2@@QEAAXXZ", "public: void __cdecl neg_t<-3>::f(void)", demangle::TEST_FULL },
	{ "??$?BPEBUops@ns@@@ops@ns@@QEBAPEAPEBU01@XZ", "public: struct ns::ops const ** __cdecl ns::ops::operator<struct ns::ops const *> struct ns::ops const **(void) const", demangle::TEST_FULL },
	{ "??1base@ns@@UEAA@XZ", "public: virtual __cdecl ns::base::~base(void)", demangle::TEST_FULL },
	{ "??1facet@locale@std@@MEAA@XZ", "protected: virtual __cdecl std::locale::facet::~facet(void)", demangle::TEST_FULL },
	{ "??0bad_alloc@std@@AEAA@QEBD@Z", "private: __cdecl std::bad_alloc::bad_alloc(char const *const)", demangle::TEST_FULL },
	{ "??$deep@N@?$inner_t@D@?$outer_t@H@@SAXHDN@Z", "public: static void __cdecl outer_t<int>::inner_t<char>::deep<double>(int, char, double)", demangle::TEST_FULL },
	{ "?StaticInitialize@?$ThreadProxyFactory@VFreeThreadProxy@details@Concurrency@@@details@Concurrency@@KAXXZ", "protected: static void __cdecl Concurrency::details::ThreadProxyFactory<class Concurrency::details::FreeThreadProxy>::StaticInitialize(void)", demangle::TEST_FULL },
	{ "?_Apply_annotation@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAXQEBD_K11@Z", "private: static void __cdecl std::basic_string<char, struct std::char_traits<char>, class std::allocator<char>>::_Apply_annotation(char const *const, unsigned __int64, unsigned __int64, unsigned __int64)", demangle::TEST_FULL },
	{ "?take_holder@ns@@YAXPEAU<unnamed-type-member>@holder@1@W4<unnamed-type-e>@31@@Z", "void __cdecl ns::take_holder(struct ns::holder::<unnamed-type-member> *, enum ns::holder::<unnamed-type-e>)", demangle::TEST_FULL },
	{ "?srw@dbg_eng_data@?A0xbc047679@@0U_RTL_SRWLOCK@@A", "private: static struct _RTL_SRWLOCK `anonymous namespace'::dbg_eng_data::srw", demangle::TEST_FULL },
	{ "??$consume@HNDAEAUS@@@@YAX$$QEAH$$QEAN$$QEADAEAUS@@@Z", "void __cdecl consume<int, double, char, struct S &>(int &&, double &&, char &&, struct S &)", demangle::TEST_FULL },
	{ "??$exchange@PEAV_Facet_base@std@@$$T@std@@YAPEAV_Facet_base@0@AEAPEAV10@$$QEA$$T@Z", "class std::_Facet_base * __cdecl std::exchange<class std::_Facet_base *, std::nullptr_t>(class std::_Facet_base *&, std::nullptr_t &&)", demangle::TEST_FULL },
	{ "??$call0@P6AHXZ@@YAHP6AHXZ@Z", "int __cdecl call0<int (__cdecl *)(void)>(int (__cdecl *)(void))", demangle::TEST_FULL },
	{ "?_Push@_Micro_queue@details@Concurrency@@QEAAXPEAX_KAEAV_Concurrent_queue_base_v4@23@P8423@EAAXAEAU_Page@423@10@Z@Z", "public: void __cdecl Concurrency::details::_Micro_queue::_Push(void *, unsigned __int64, class Concurrency::details::_Concurrent_queue_base_v4 &, void (__cdecl Concurrency::details::_Concurrent_queue_base_v4::*)(struct Concurrency::details::_Concurrent_queue_base_v4::_Page &, unsigned __int64, void *))", demangle::TEST_FULL },
	{ "??$nt@$02@@YAAEAHAEAY02H@Z", "int & __cdecl nt<3>(int (&)[3])", demangle::TEST_FULL },
	{ "??$nttf@$04@@YAXU?$ntt@$05@@U?$ntt@$09@@U?$ntt@$00@@U?$ntt@$01@@@Z", "void __cdecl nttf<5>(struct ntt<6>, struct ntt<10>, struct ntt<1>, struct ntt<2>)", demangle::TEST_FULL },
	{ "?dtor$1@?0???$use_facet@V?$collate@D@std@@@std@@YAAEBV?$collate@D@0@AEBVlocale@0@@Z@4HA", "int `class dtor$1::collate<char> const & __cdecl std::use_facet<class std::collate<char>>(class dtor$1::locale const &)'::`1'::dtor$1", demangle::TEST_FULL },
	{ "?Find@?$Hash@II@details@Concurrency@@QEAAPEAUListNode@123@AEBIPEAI@Z", "public: struct Concurrency::details::Hash<unsigned int, unsigned int>::ListNode * __cdecl Concurrency::details::Hash<unsigned int, unsigned int>::Find(unsigned int const &, unsigned int *)", demangle::TEST_FULL },
	{ "?__DOUBLE_POW5_INV_SPLIT@std@@3QAY01$$CB_KA", "unsigned __int64 const (*const std::__DOUBLE_POW5_INV_SPLIT)[2]", demangle::TEST_FULL },
	{ "??$f@$$V@?$variadic_holder@HDN@@QEAAXHDN@Z", "public: void __cdecl variadic_holder<int, char, double>::f<>(int, char, double)", demangle::TEST_FULL },
	{ "?$S1@?1??structured@@YAXXZ@4UP@?1??1@YAXXZ@A", "struct `void __cdecl structured(void)'::`2'::P `void __cdecl structured(void)'::`2'::$S1", demangle::TEST_FULL },
	{ "?noexcept_fp@@YAXP6AXX_EP6AHH@_E@Z", "void __cdecl noexcept_fp(void (__cdecl *)(void) noexcept, int (__cdecl *)(int) noexcept)", demangle::TEST_FULL },
	{ "?more@@YAXU?$_BitInt@$0CF@@__clang@@U?$_UBitInt@$08@2@T?$__vector@H$03@2@U?$_Complex@N@2@P6APEAY02HH@ZP6AP6AXH@ZP6AXH@Z@Z@Z", "void __cdecl more(struct __clang::_BitInt<37>, struct __clang::_UBitInt<9>, union __clang::__vector<int, 4>, struct __clang::_Complex<double>, int (* (__cdecl *)(int))[3], void (__cdecl * (__cdecl *)(void (__cdecl *)(int)))(int))", demangle::TEST_FULL },
	{ "?varargs@@YAXPEBDZZ", "void __cdecl varargs(char const *, ...)", demangle::TEST_FULL },
	{ "?dtor$45@?0??_Makexloc@_Locimp@locale@std@@CAXAEBV_Locinfo@3@HPEAV123@PEBV23@@Z@4HA", "int `private: static void __cdecl std::locale::_Locimp::_Makexloc(class locale::_Locinfo const &, int, class locale::_Locimp::_Makexloc *, class locale::_Locimp const *)'::`1'::dtor$45", demangle::TEST_FULL },
	{ "?$RT1@ref_temp@@3AEBUthing@@EB", "struct thing const &ref_temp::$RT1", demangle::TEST_FULL },
	{ "??Wops@ns@@QEBA_NAEBU01@@Z", "public: bool __cdecl ns::ops::operator||(struct ns::ops const &) const", demangle::TEST_FULL },
	{ "??$gt@H@@YA_NH@Z", "bool __cdecl gt<int>(int)", demangle::TEST_FULL },
	{ "?_Get_any@_Minmax_traits_8_sse@?A0x8417fefe@@SA_JT__m128i@@@Z", "public: static __int64 __cdecl `anonymous namespace'::_Minmax_traits_8_sse::_Get_any(union __m128i)", demangle::TEST_FULL },
	{ "??$count_of@HHH@@YA_KHHH@Z", "unsigned __int64 __cdecl count_of<int, int, int>(int, int, int)", demangle::TEST_FULL },
	{ "??1?$basic_string@_WU?$char_traits@_W@std@@U?$allocator@_W@2@@std@@QEAA@XZ", "public: __cdecl std::basic_string<wchar_t, struct std::char_traits<wchar_t>, struct std::allocator<wchar_t>>::~basic_string<wchar_t, struct std::char_traits<wchar_t>, struct std::allocator<wchar_t>>(void)", demangle::TEST_FULL },
	{ "?_Special_X_table@?$_General_precision_tables_2@M@std@@2QBIB", "public: static unsigned int const *const std::_General_precision_tables_2<float>::_Special_X_table", demangle::TEST_FULL },
	{ "??_U@YAPEAX_K@Z", "void * __cdecl operator new[](unsigned __int64)", demangle::TEST_FULL },
	{ "?freq_cached@?1??_Query_perf_frequency@@9@4U?$atomic@_J@std@@A", "struct std::atomic<__int64> `extern \"C\" _Query_perf_frequency'::`2'::freq_cached", demangle::TEST_FULL },
	{ "??Bops@ns@@QECAPEBDXZ", "public: char const * __cdecl ns::ops::operator char const *(void) volatile", demangle::TEST_FULL },
	{ "?clone@left@ns@@QEBAPEAUbase@2@XZ", "public: struct ns::base * __cdecl ns::left::clone(void) const", demangle::TEST_FULL },
	{ "??Iops@ns@@QEBA?AU01@AEBU01@@Z", "public: struct ns::ops __cdecl ns::ops::operator&(struct ns::ops const &) const", demangle::TEST_FULL },
	{ "?_Byte_reverse_table@details@Concurrency@@3QBEB", "unsigned char const *const Concurrency::details::_Byte_reverse_table", demangle::TEST_FULL },
	{ "??$alias_take@H@@YAXPEAHPEAPEAH@Z", "void __cdecl alias_take<int>(int *, int **)", demangle::TEST_FULL },
	{ "??$?RH@<lambda_1>@?0???$templated_lambda@H@@YAXH@Z@QEBA?A?<auto>@@H@Z", "public: <auto> __cdecl `void __cdecl templated_lambda<int>(int)'::`1'::<lambda_1>::operator()<int>(int) const", demangle::TEST_FULL },
	{ "?st@?1???$templated_lambda@N@@YAXN@Z@4NA", "double `void __cdecl templated_lambda<double>(double)'::`2'::st", demangle::TEST_FULL },
	{ "??_R4bad_alloc@std@@6B@", "const std::bad_alloc::`RTTI Complete Object Locator'", demangle::TEST_FULL },
	{ "_ZN3foo3barEv.cold", "foo::bar() (.cold)", demangle::TEST_FULL },
	{ "_Z3foov.isra.0", "foo() (.isra.0)", demangle::TEST_FULL },
	{ "_Z3fooi.constprop.0.cold", "foo(int) (.constprop.0.cold)", demangle::TEST_FULL },
	{ "__Z3foov", "foo()", demangle::TEST_FULL },
	{ "._Z3foov", ".foo()", demangle::TEST_FULL },
	{ "___Z3foov_block_invoke", "invocation function for block in foo()", demangle::TEST_FULL },
	{ "_GLOBAL__sub_I__ZN3foo3barEv", "global constructors keyed to foo::bar()", demangle::TEST_FULL },
	{ "_GLOBAL__sub_I_main.cpp", "global constructors keyed to main.cpp", demangle::TEST_FULL },
	{ "_GLOBAL__sub_D_main.cpp", "global destructors keyed to main.cpp", demangle::TEST_FULL },
	{ "_GLOBAL__I_main.cpp", "global constructors keyed to main.cpp", demangle::TEST_FULL },
	{ "_ZTIDF16b", "typeinfo for std::bfloat16_t", demangle::TEST_FULL },
	{ "_Z1fDB37_DU9_", "f(_BitInt(37), unsigned _BitInt(9))", demangle::TEST_FULL },
	{ "_ZN2ns3opspmEi", "ns::ops::operator->*(int)", demangle::TEST_FULL },
	{ "_Z1fIJEEvDpT_", "void f<>()", demangle::TEST_FULL },
	{ "_Z1fILb1EEvv", "void f<true>()", demangle::TEST_FULL },
	{ "_Z1fILin5EEvv", "void f<-5>()", demangle::TEST_FULL },
	{ "_Z1fIXadL_Z1gvEEEvv", "void f<&g()>()", demangle::TEST_FULL },
	{ "_ZNSaIcEC1Ev", "std::allocator<char>::allocator()", demangle::TEST_FULL },
	{ "_ZNSs4sizeEv", "std::string::size()", demangle::TEST_FULL },
	{ "_ZNSsC1Ev", "std::basic_string<char, std::char_traits<char>, std::allocator<char>>::basic_string()", demangle::TEST_FULL },
	{ "_ZN12_GLOBAL__N_13fooEv", "(anonymous namespace)::foo()", demangle::TEST_FULL },
	{ "_Z1fM1AKFvvE", "f(void (A::*)() const)", demangle::TEST_FULL },
	{ "_Z1fRA3_i", "f(int (&) [3])", demangle::TEST_FULL },
	{ "_Z1fPFPFviEiE", "f(void (* (*)(int))(int))", demangle::TEST_FULL },
	{ "??_C@_05ABCDEFGH@hello?$AA@", "\"hello\"", demangle::TEST_FULL },
	{ "??_C@_15ABCDEFGH@?$AAh?$AAi?$AA?$AA@", "L\"hi\"", demangle::TEST_FULL },
	{ ".?AVfoo@@", "class foo `RTTI Type Descriptor Name'", demangle::TEST_FULL },
	{ "?x@@3HA", "int x", demangle::TEST_FULL },
	{ "?f@@YAXXZ", "void __cdecl f(void)", demangle::TEST_FULL },
	{ "?f@@YAHH@Z", "int __cdecl f(int)", demangle::TEST_FULL },
	{ "?f@@YAXZZ", "void __cdecl f(...)", demangle::TEST_FULL },
	{ "??0?$vector@H@std@@QEAA@XZ", "public: __cdecl std::vector<int>::vector<int>(void)", demangle::TEST_FULL },
	{ "?f@?A0x12345678@@YAXXZ", "void __cdecl `anonymous namespace'::f(void)", demangle::TEST_FULL },
	{ "_ZNSt6vectorIiSaIiEE9push_backERKi", "std::vector<int, std::allocator<int>>::push_back", demangle::TEST_SHORT },
	{ "_ZN3foo3barEv.cold", "foo::bar (.cold)", demangle::TEST_SHORT },
	{ "_RNvC6_123foo3bar", "123foo::bar", demangle::TEST_FULL },
	{ "_RNCNCNgCs6DXkGYLi8lr_2cc5spawn00B5_", "cc::spawn::{closure#0}::{closure#0}", demangle::TEST_FULL },
	{ "_RINbNbCskIICzLVDPPb_5alloc5alloc8box_freeDINbNiB4_5boxed5FnBoxuEp6OutputuEL_ECs1iopQbuBiw2_3std", "alloc::alloc::box_free::<dyn alloc::boxed::FnBox<(), Output = ()>>", demangle::TEST_FULL },
	{ "_RMC0INtC8arrayvec8ArrayVechKj7b_E", "<arrayvec::ArrayVec<u8, 123usize>>", demangle::TEST_FULL },
	{ "_RINvNtC3std3mem8align_ofjE", "std::mem::align_of::<usize>", demangle::TEST_FULL },
	{ "_RINvNtC3std3mem8align_ofjE", "std::mem::align_of", demangle::TEST_SHORT },
	{ "_RNvNvMCs4fqI2P2rA04_13const_genericINtB4_3FooKpE3foo3FOO", "<const_generic::Foo<_>>::foo::FOO", demangle::TEST_FULL },
	{ "_RNvXCs4fqI2P2rA04_5implsINtB2_3BoxRL_eENtNtCs1_4core3fmt7Display3fmt", "<impls::Box<&str> as core::fmt::Display>::fmt", demangle::TEST_FULL },
	{ "_RINvC4test1fFG0_RL1_hRL0_hEuE", "test::f::<for<'a, 'b> fn(&'a u8, &'b u8)>", demangle::TEST_FULL },
	{ "_RINvC4test1fTjbcEE", "test::f::<(usize, bool, char)>", demangle::TEST_FULL },
	{ "_RINvC4test1fTjEE", "test::f::<(usize,)>", demangle::TEST_FULL },
	{ "_RINvC4test1fAhj4_E", "test::f::<[u8; 4usize]>", demangle::TEST_FULL },
	{ "_RINvC4test1fKanb_E", "test::f::<-11i8>", demangle::TEST_FULL },
	{ "_RINvC4test1fKb1_Kc61_E", "test::f::<true, 'a'>", demangle::TEST_FULL },
	{ "_RINvC4test1fFUKCPhEyE", "test::f::<unsafe extern \"C\" fn(*const u8) -> u64>", demangle::TEST_FULL },
	{ "_RNvC4testu10mnchen_3ya", "test::m\xfcnchen", demangle::TEST_FULL },
	{ "_RNvC4test3foo.llvm.123", "test::foo (.llvm.123)", demangle::TEST_FULL },
	{ "_RNvC4test3foo.llvm.123", "test::foo", demangle::TEST_SHORT },
	{ "__RNvC4test3foo", "test::foo", demangle::TEST_FULL },
	{ "_RB_", "", demangle::TEST_REJECT },
	{ "_RNvC4test", "", demangle::TEST_REJECT },
	{ "_RNvC4test3fooZ", "", demangle::TEST_REJECT },
	{ "_RINvC4test1fKj1g_E", "", demangle::TEST_REJECT },
	{ "_ZN4core3fmt5write17h0123456789abcdefE", "core::fmt::write", demangle::TEST_DISPLAY },
	{ "_ZN4core3fmt5write17h0123456789abcdeZE", "core::fmt::write::h0123456789abcdeZ", demangle::TEST_DISPLAY },
	{ "_ZTv0_n24_N2ns4left5cloneEv", "virtual thunk to ns::left::clone", demangle::TEST_SHORT },
	{ "_ZZ7lambdasvE2tl", "lambdas()::tl", demangle::TEST_SHORT },
	{ "_ZNK3Foo3getIiEET_v", "Foo::get<int>", demangle::TEST_SHORT },
	{ "_ZTV3Foo", "vtable for Foo", demangle::TEST_SHORT },
	{ "?push_back@?$vector@HV?$allocator@H@std@@@std@@QEAAXAEBH@Z", "std::vector<int, class std::allocator<int>>::push_back", demangle::TEST_SHORT },
	{ "??_7type_info@@6B@", "type_info::`vftable'", demangle::TEST_SHORT },
	{ "?x@@3HA", "x", demangle::TEST_SHORT },
	{ "??0?$vector@H@std@@QEAA@XZ", "std::vector<int>::vector<int>", demangle::TEST_SHORT },
	{ ".?AVfoo@@", "class foo `RTTI Type Descriptor Name'", demangle::TEST_SHORT },
	{ "main", "", demangle::TEST_REJECT },
	{ "", "", demangle::TEST_REJECT },
	{ "_Z", "", demangle::TEST_REJECT },
	{ "_Z3fooX", "", demangle::TEST_REJECT },
	{ "_ZN3foo", "", demangle::TEST_REJECT },
	{ "_ZNK", "", demangle::TEST_REJECT },
	{ "_Z1fS0_", "", demangle::TEST_REJECT },
	{ "_Z1fT_", "", demangle::TEST_REJECT },
	{ "_Z9tooshort", "", demangle::TEST_REJECT },
	{ "_Z1fIiEvT0_", "", demangle::TEST_REJECT },
	{ "_Z1fv junk", "", demangle::TEST_REJECT },
	{ "?", "", demangle::TEST_REJECT },
	{ "?x@@", "", demangle::TEST_REJECT },
	{ "??_C@_0", "", demangle::TEST_REJECT },
	{ "?foo@@YAXH", "", demangle::TEST_REJECT },
	{ "?f@@YAX9@Z", "", demangle::TEST_REJECT },
	{ "??_7a@@6", "", demangle::TEST_REJECT },
	{ "$s4main3fooyyF", "main.foo() -> ()", demangle::TEST_FULL },
	{ "$s4main3fooyySiF", "main.foo(Swift.Int) -> ()", demangle::TEST_FULL },
	{ "$s4main5greet4nameySS_tF", "main.greet(name: Swift.String) -> ()", demangle::TEST_FULL },
	{ "$s4main5greet4nameySS_tF", "main.greet(name: Swift.String)", demangle::TEST_SHORT },
	{ "$s4main3foo1a1bSiSi_SitF", "main.foo(a: Swift.Int, b: Swift.Int) -> Swift.Int", demangle::TEST_FULL },
	{ "$s4main3foo_1bySi_SitF", "main.foo(_: Swift.Int, b: Swift.Int) -> ()", demangle::TEST_FULL },
	{ "$sSS7cStringSSSPys4Int8VG_tcfC", "Swift.String.init(cString: Swift.UnsafePointer<Swift.Int8>) -> Swift.String", demangle::TEST_FULL },
	{ "$s4main5CountV5valueSivg", "main.Count.value.getter : Swift.Int", demangle::TEST_FULL },
	{ "$s4main7counterSivp", "main.counter : Swift.Int", demangle::TEST_FULL },
	{ "$s4main3FooC3baryyF", "main.Foo.bar() -> ()", demangle::TEST_FULL },
	{ "$s4main3FooV4makeACyFZ", "static main.Foo.make() -> main.Foo", demangle::TEST_FULL },
	{ "$s4main3fooySiSgSaySSGF", "main.foo([Swift.String]) -> Swift.Int?", demangle::TEST_FULL },
	{ "$s4main3fooySDySSSiGSiF", "main.foo(Swift.Int) -> [Swift.String : Swift.Int]", demangle::TEST_FULL },
	{ "$s4main3fooyyxlF", "main.foo<A>(A) -> ()", demangle::TEST_FULL },
	{ "$s4main3fooyyxSHRzlF", "main.foo<A where A: Swift.Hashable>(A) -> ()", demangle::TEST_FULL },
	{ "$s4main3fooyyFyycfU_", "closure #1 in main.foo() -> ()", demangle::TEST_FULL },
	{ "$s4main3FooCMa", "type metadata accessor for main.Foo", demangle::TEST_FULL },
	{ "$s4main3FooVMn", "nominal type descriptor for main.Foo", demangle::TEST_FULL },
	{ "$s4main3FooCN", "type metadata for main.Foo", demangle::TEST_FULL },
	{ "$s4main3FooC3baryyFTo", "@objc main.Foo.bar() -> ()", demangle::TEST_FULL },
	{ "$s4main3FooVAA1PPAAWP", "protocol witness table for main.Foo : main.P in main", demangle::TEST_FULL },
	{ "$s4main3FooV3bar1xySi_tFAA1PPAAWP", "", demangle::TEST_REJECT },
	{ "$s4main3FooVAA1PPAAAA3baryyFTW", "protocol witness for main.bar() -> () in conformance main.Foo : main.P in main", demangle::TEST_FULL },
	{ "$s4main9CountdownV0B5TimerVN", "type metadata for main.Countdown.CountdownTimer", demangle::TEST_FULL },
	{ "$s4main1VV1poiyACAC_ACtFZ", "static main.V.+ infix(main.V, main.V) -> main.V", demangle::TEST_FULL },
	{ "$sSS4mainE5shoutSSyF", "(extension in main):Swift.String.shout() -> Swift.String", demangle::TEST_FULL },
	{ "$sSiSgD", "Swift.Int?", demangle::TEST_FULL },
	{ "$s4main3BoxVySSSicig", "main.Box.subscript.getter : (Swift.Int) -> Swift.String", demangle::TEST_FULL },
	{ "$s4main3FooCACycfC", "main.Foo.__allocating_init() -> main.Foo", demangle::TEST_FULL },
	{ "$s4main3FooCfD", "main.Foo.__deallocating_deinit", demangle::TEST_FULL },
	{ "$s4main4loadSSyYaKF", "main.load() async throws -> Swift.String", demangle::TEST_FULL },
	{ "$s4main3foo", "", demangle::TEST_REJECT },
	{ "$s4main3fooyyZ", "", demangle::TEST_REJECT },
	{ "$s4main3fooyyF9", "", demangle::TEST_REJECT },
};

const int32_t demangle::test_case_count = sizeof ( test_cases ) / sizeof ( test_cases [ 0 ] );

void demangle::test_append ( wchar_t* report, int32_t room, int32_t& used, const char* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *text ) );

	if ( room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void demangle::test_append ( wchar_t* report, int32_t room, int32_t& used, const wchar_t* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = *text;

	if ( room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void demangle::test_append_number ( wchar_t* report, int32_t room, int32_t& used, int32_t value ) {

	char digits [ 16 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value && count < 15 );

	char text [ 16 ];

	for ( int32_t i = 0; i < count; i++ )
		text [ i ] = digits [ count - 1 - i ];

	text [ count ] = 0;
	test_append ( report, room, used, text );

}

bool demangle::test_matches ( const wchar_t* got, const char* want ) {

	int32_t i = 0;

	for ( ; want [ i ]; i++ ) {

		if ( got [ i ] != static_cast < wchar_t > ( static_cast < uint8_t > ( want [ i ] ) ) )
			return false;

	}

	return got [ i ] == 0;

}

void demangle::test_survive ( const char* text ) {

	wchar_t out [ 512 ];

	demangle::demangle ( text, out, 512 );
	demangle::short_name ( text, out, 512 );

}

void demangle::test_push_text ( base::list < char >& text, const char* value ) {

	for ( ; *value; value++ )
		text.push ( *value );

}

int32_t demangle::test_stress ( ) {

	int32_t failures = 0;
	base::list < char > text;

	for ( int32_t i = 0; i < test_case_count; i++ ) {

		const char* mangled = test_cases [ i ].mangled;
		int32_t length = 0;

		while ( mangled [ length ] )
			length++;

		for ( int32_t cut = 0; cut < length; cut++ ) {

			text.clear ( );

			for ( int32_t k = 0; k < cut; k++ )
				text.push ( mangled [ k ] );

			text.push ( 0 );
			test_survive ( text.data ( ) );

		}

	}

	const char* heads [ ] = { "_Z1f", "_Z1fI", "?x@@3", "?f@@YAX" };
	const char* bodies [ ] = { "P", "IJ", "V?$a@", "P6AX" };

	for ( int32_t h = 0; h < 4; h++ ) {

		text.clear ( );
		test_push_text ( text, heads [ h ] );

		for ( int32_t r = 0; r < 3000; r++ )
			test_push_text ( text, bodies [ h ] );

		text.push ( 'i' );
		text.push ( 0 );

		wchar_t out [ 256 ];

		if ( demangle::demangle ( text.data ( ), out, 256 ) )
			failures++;

	}

	text.clear ( );
	test_push_text ( text, "_Z1fPFviE" );

	for ( int32_t r = 0; r < 30; r++ )
		test_push_text ( text, "PFvS0_S0_E" );

	text.push ( 0 );
	test_survive ( text.data ( ) );

	return failures;

}

int32_t demangle::self_test ( wchar_t* report, int32_t room ) {

	int32_t used = 0;
	int32_t failures = 0;
	wchar_t got [ 2048 ];

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 0; i < test_case_count; i++ ) {

		const test_case& item = test_cases [ i ];
		bool produced = false;

		got [ 0 ] = 0;

		if ( item.mode == TEST_SHORT )
			produced = short_name ( item.mangled, got, 2048 );
		else if ( item.mode == TEST_DISPLAY )
			produced = display_name ( item.mangled, got, 2048 );
		else
			produced = demangle ( item.mangled, got, 2048 );

		bool ok = item.mode == TEST_REJECT ? !produced : produced && test_matches ( got, item.expected );

		if ( ok )
			continue;

		failures++;

		if ( !report || room <= 0 )
			continue;

		test_append ( report, room, used, "FAIL " );
		test_append ( report, room, used, item.mangled );
		test_append ( report, room, used, "\n  want: " );
		test_append ( report, room, used, item.mode == TEST_REJECT ? "(rejected)" : item.expected );
		test_append ( report, room, used, "\n  got:  " );

		if ( produced )
			test_append ( report, room, used, got );
		else
			test_append ( report, room, used, "(rejected)" );

		test_append ( report, room, used, "\n" );

	}

	int32_t stressed = test_stress ( );
	int32_t passed = test_case_count - failures;

	failures += stressed;

	if ( report && room > 0 ) {

		if ( stressed ) {

			test_append ( report, room, used, "stress inputs accepted: " );
			test_append_number ( report, room, used, stressed );
			test_append ( report, room, used, "\n" );

		}

		test_append_number ( report, room, used, passed );
		test_append ( report, room, used, " of " );
		test_append_number ( report, room, used, test_case_count );
		test_append ( report, room, used, " demangler cases passed" );

	}

	return failures;

}