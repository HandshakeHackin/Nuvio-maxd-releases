#include "trailer_options_boundary.hpp"
#include <cassert>
#include <iostream>
int main(){
 sx::Session s;const std::string id="abcdefghijk",url="https://www.youtube.com/watch?v="+id;
 assert(!s.detail_trailer_unavailable("https://private.invalid/token")&&!s.chosen);
 assert(s.detail_trailer_unavailable(id)&&s.dropdown.options.size()==3);s.pick(0);
 assert(s.sign_in_open&&s.sign_in.link_only&&!s.sign_in.text_payload&&s.sign_in.link==url&&s.sign_in.qr_size>=21);
 assert(s.sign_in.qr_modules.size()==std::size_t(s.sign_in.qr_size*s.sign_in.qr_size));
 s.sign_in_open=false;assert(s.detail_trailer_unavailable(id));s.pick(1);assert(s.tries==1&&!s.sign_in_open);
 assert(s.detail_trailer_unavailable(id));s.pick(2);assert(s.tries==1&&!s.sign_in_open);
 assert(s.detail_trailer_unavailable(id));auto stale=s.chosen;++s.profile_generation_;stale(0);assert(!s.sign_in_open);
 assert(s.detail_trailer_unavailable(id));stale=s.chosen;++s.d_meta_gen_;stale(0);assert(!s.sign_in_open);
 assert(s.detail_trailer_unavailable(id));stale=s.chosen;*s.d_cancel_=true;stale(0);assert(!s.sign_in_open);s.d_cancel_=std::make_shared<std::atomic<bool>>(false);
 assert(s.detail_trailer_unavailable(id));stale=s.chosen;s.watching=true;stale(0);assert(!s.sign_in_open&&!s.detail_trailer_unavailable(id));s.watching=false;
 assert(s.detail_trailer_unavailable(id));stale=s.chosen;s.resuming_=true;stale(0);assert(!s.sign_in_open);s.resuming_=false;
 assert(s.detail_trailer_unavailable(id));stale=s.chosen;s.profile_ready_=false;stale(0);assert(!s.sign_in_open);
 std::cout<<"Trailer fallback: official URL identity, real QR generation, retry/cancel and profile/title/playback/cancellation guards passed\n";
}
